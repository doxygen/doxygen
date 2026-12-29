import os
import re
import sys


class Sqlite2Jsonml:
    import sqlite3
    import json

    def __init__(self, inputdir, test_out):
        self.inputdir = inputdir
        self.test_out = test_out
        self.doxygen_version = None
        self.dbname = os.path.join(self.test_out, "out", "doxygen_sqlite3.db")

    def __dict_factory(self, cursor, row):
        d = {}
        for idx, col in enumerate(cursor.description):
            d[col[0]] = row[idx]
        return d

    def __open_db(self):
        if not os.path.isfile(self.dbname):
            raise BaseException("invalid database %s" % self.dbname)
        self.conn = self.sqlite3.connect(self.dbname)
        self.conn.execute('PRAGMA temp_store = MEMORY;')
        self.conn.row_factory = self.__dict_factory
        return True

    def __db2dict(self):
        tables = self.conn.execute(
            "SELECT name FROM sqlite_master"
            " WHERE type='table' OR type='view';")
        o = {}
        for t in tables.fetchall():
            t_name = t['name']
            q = f'SELECT * FROM {t_name}'
            print(f"{q}")
            c = self.conn.execute(q)
            o.update([(t_name, [])])
            for r in c.fetchall():
                o[t_name].append(r)
        # delete it so it won't be compared against the reference Json.
        if 'meta' in o:
            del o['meta']
        return o

    def __get_file_name(self, deffile_id):
        rv = self.conn.execute(
            "SELECT COUNT(name) FROM path WHERE rowid=?",
            [deffile_id]).fetchone()
        if rv['COUNT(name)'] > 1:
            print(f"WARNING: non-uniq fileid [{deffile_id}]."
                  " Considering only the first match.", file=sys.stderr)
        for r in self.conn.execute("SELECT name FROM path WHERE rowid=?",
                                   [deffile_id]).fetchall():
            return r['name']
        return ""

    def __get_refid(self, rlist, rowid):
        for el in rlist:
            if el['rowid'] == rowid:
                return el['refid']
        return None

    # Map a memberdef.kind to the sectiondef.kind
    __KIND_TO_SECTION = {
        'macro definition': 'define',
        'function':         'func',
        'variable':         'var',
        'typedef':          'typedef',
        'enumeration':      'enum',
    }
    # Map a memberdef.kind to the 'kind' attribute value the XML backend
    # writes on the <memberdef> element.
    __KIND_TO_MEMBER = {
        'macro definition': 'define',
        'enumeration':      'enum',
    }

    def __member_section_kind(self, kind):
        return self.__KIND_TO_SECTION.get(kind, kind)

    def __member_kind(self, kind):
        return self.__KIND_TO_MEMBER.get(kind, kind)

    # compound kinds that use prot-prefixed sectiondef kind strings
    _CLASS_KINDS = frozenset(['class', 'struct', 'interface', 'exception',
                              'protocol', 'category', 'service', 'singleton',
                              'union', 'type'])

    def __compute_section_kind(self, compound_kind, member_kind, prot,
                               is_static):
        '''Return the sectiondef.kind string for this compound+member
        combination.'''
        prot_pfx = ['public', 'protected', 'private',
                    'package'][prot if prot is not None else 0]
        if compound_kind in self._CLASS_KINDS:
            mk = self.__member_kind(member_kind)
            if mk == 'function':
                return prot_pfx + ('-static-func' if is_static else '-func')
            elif mk == 'variable':
                return prot_pfx + '-attrib'
            elif mk in ('enum', 'typedef'):
                return prot_pfx + '-type'
            elif mk == 'property':
                return 'property'
            elif mk == 'slot':
                return prot_pfx + '-slot'
            elif mk == 'signal':
                return prot_pfx + '-signal'
            elif mk == 'friend':
                return prot_pfx + '-friend'
            else:
                return mk
        # file / namespace / group: flat section kind
        return self.__KIND_TO_SECTION.get(member_kind, member_kind)

    @staticmethod
    def __coerce(v):
        # The reference XSLT-transform renders numeric-looking text as
        # JSON numbers; mirror that so initializer/enumvalue text is same.
        if isinstance(v, str):
            s = v.strip()
            try:
                if re.fullmatch(r'-?\d+', s):
                    return int(s)
                if re.fullmatch(r'-?\d+\.\d+', s):
                    return float(s)
            except (ValueError, TypeError):
                pass
        return v

    @staticmethod
    def __xslt_scalar(s):
        # encode-value as xml-to-jsonml.xsl does:
        #   plain numbers (no leading zero, no surrounding whitespace) become JSON numbers,
        #   newlines are dropped
        if (re.fullmatch(r'-?\d+(\.\d+)?', s)
                and not (s.startswith('0') and s != '0')):
            return float(s) if '.' in s else int(s)
        return s.replace('\n', '')

    def __frag_items(self, blob):
        # Decode a linkified JsonML
        if not blob:
            return []
        try:
            items = self.json.loads('[%s]' % blob)
        except (ValueError, TypeError):
            items = [blob]
        return items

    def __frag_text(self, blob):
        # Flatten a JsonML list to plain text
        return ''.join(c if isinstance(c, str) else str(c[-1])
                       for c in self.__frag_items(blob))

    def __frag(self, tag, blob):
        # Build [tag, children...] from a JsonML
        node = [tag]
        for c in self.__frag_items(blob):
            if isinstance(c, str):
                if c.strip() == '':
                    continue
                node.append(self.__xslt_scalar(c))
            else:
                node.append(c)
        return node

    def __xslt_norm(self, node):
        # Apply the XSLT scalar encoding to every attribute value and text
        if isinstance(node, str):
            return self.__xslt_scalar(node)
        if isinstance(node, dict):
            return {k: self.__xslt_norm(v) for k, v in node.items()}
        if isinstance(node, list):
            return ([node[0]] + [self.__xslt_norm(c) for c in node[1:]]
                    if node else node)
        return node

    def __graph(self, tag, blob):
        # Build [tag, node...] from a JsonML
        if not blob:
            return None
        return [tag] + [self.__xslt_norm(n) for n in self.__frag_items(blob)]

    def __doc_child(self, tag, blob):
        # Build a [tag, ...] jsonML node from a JSON doc-blob column, or an
        # empty [tag] element when the column is NULL/empty.
        if blob:
            try:
                return self.json.loads('["%s", %s]' % (tag, blob))
            except ValueError as e:
                print(e)
                print(blob)
        return [tag]

    def __enum_values(self, tables, enum_rowid):
        enum_refid = self.__get_refid(tables['refid'], enum_rowid)
        result = []
        if enum_refid is None:
            return result
        prot_tbl = ['public']
        enum_base, _, enum_anchor = enum_refid.rpartition('_1')
        for ev in tables['memberdef']:
            if ev['kind'] != 'enumvalue':
                continue
            ev_refid = self.__get_refid(tables['refid'], ev['rowid'])
            if not ev_refid or ev_refid == enum_refid:
                continue
            ev_base, _, ev_anchor = ev_refid.rpartition('_1')
            if (ev_base != enum_base
                    or not (ev_anchor.startswith(enum_anchor)
                            or ev_anchor.startswith('g' + enum_anchor))):
                continue
            node = ['enumvalue',
                    {'id': ev_refid,
                     'prot': prot_tbl[ev['prot'] if ev['prot'] is not None
                                      else 0]},
                    ['name', ev['name']]]
            if ev['initializer']:
                node.append(self.__frag('initializer', ev['initializer']))
            node.append(self.__doc_child('briefdescription',
                                         ev['briefdescription']))
            node.append(self.__doc_child('detaileddescription',
                                         ev['detaileddescription']))
            result.append(node)
        return result

    def __templateparamlist(self, tables, owner_rowid):
        rows = [tp for tp in tables.get('templateparam', [])
                if tp['owner_rowid'] == owner_rowid]
        if not rows:
            return None
        params = {p['rowid']: p for p in tables.get('param', [])}
        tpl = ['templateparamlist']
        for tp in sorted(rows, key=lambda r: r['rowid']):
            if tp['param_id'] is None:
                continue  # marker row of an empty template<> list
            p = params.get(tp['param_id'])
            if p is None:
                continue
            node = ['param']
            if p.get('type'):
                node.append(self.__frag('type', p['type']))
            if p.get('declname'):
                node.append(['declname', p['declname']])
                node.append(['defname', p['defname'] or p['declname']])
            if p.get('defval'):
                node.append(self.__frag('defval', p['defval']))
            if p.get('typeconstraint'):
                # C# where clause
                node.append(['typeconstraint', p['typeconstraint']])
            tpl.append(node)
        return tpl

    def __requirement_refs(self, tables, owner_rowid):
        # [satisfies|verifies, [requirement,{refid},title]...]
        rows = sorted((r for r in tables.get('requirementref', [])
                       if r['owner_rowid'] == owner_rowid),
                      key=lambda r: r['rowid'])
        nodes = []
        for typ in ('satisfies', 'verifies'):
            reqs = [['requirement', {'refid': r['requirement_refid']},
                     self.__xslt_scalar(r['title'] or '')]
                    for r in rows if r['type'] == typ]
            if reqs:
                nodes.append([typ] + reqs)
        return nodes

    def __memberdef_jsonml(self, tables, memberdef):
        _tbl = ['no', 'yes']
        prot_tbl = ['public', 'protected', 'private', 'package']
        virt_tbl = ['non-virtual', 'virtual', 'pure-virtual']

        def _b(v):
            return _tbl[v if v is not None else 0]
        kind = self.__member_kind(memberdef['kind'])
        attrs = {
            'id': self.__get_refid(tables['refid'], memberdef['rowid']),
            'kind': kind,
            'prot': prot_tbl[memberdef['prot']
                             if memberdef['prot'] is not None else 0],
            'static': _b(memberdef['static']),
        }
        # optional specifiers: the XML writes them only when set
        for flag in ('nodiscard', 'constexpr', 'consteval', 'constinit',
                     'extern'):
            if memberdef.get(flag):
                attrs[flag] = 'yes'
        # function-like members carry the full C++ qualifier attribute set
        if kind == 'function':
            attrs['const'] = _b(memberdef['const'])
            attrs['explicit'] = _b(memberdef['explicit'])
            attrs['inline'] = _b(memberdef['inline'])
            attrs['virt'] = virt_tbl[memberdef['virt']
                                     if memberdef['virt'] is not None else 0]
            if memberdef.get('refqual'):
                # & / && qualified member function
                attrs['refqual'] = memberdef['refqual']
            for flag in ('final', 'sealed', 'new', 'optional', 'required',
                         'noexcept', 'volatile'):
                if memberdef.get(flag):
                    attrs[flag] = 'yes'
            if memberdef.get('noexceptexpression'):
                attrs['noexceptexpression'] = memberdef['noexceptexpression']
        elif kind == 'variable':
            attrs['mutable'] = _b(memberdef['mutable'])
            if memberdef.get('thread_local'):
                attrs['thread_local'] = 'yes'
        elif kind == 'enum':
            attrs['strong'] = _b(memberdef['strong']
                                 if 'strong' in memberdef else 0)
        elif kind == 'property':
            # Objective-C/C# style property accessor flags
            attrs['readable'] = _b(memberdef.get('readable'))
            attrs['writable'] = _b(memberdef.get('writable'))
            attrs['gettable'] = _b(memberdef.get('gettable'))
            attrs['privategettable'] = _b(memberdef.get('privategettable'))
            attrs['protectedgettable'] = _b(memberdef.get('protectedgettable'))
            attrs['settable'] = _b(memberdef.get('settable'))
            attrs['privatesettable'] = _b(memberdef.get('privatesettable'))
            attrs['protectedsettable'] = _b(memberdef.get('protectedsettable'))
            if memberdef.get('initonly'):
                attrs['initonly'] = 'yes'  # C# init accessor
        mdef = ['memberdef', attrs]
        # templateparamlist is the first child of memberdef in the XML
        tpl = self.__templateparamlist(tables, memberdef['rowid'])
        if tpl:
            mdef.append(tpl)

        # define omits type/definition/argsstring entirely.
        # enum has a type but no definition/argsstring.
        # everything else emits all three (empty element when NULL).
        def _txt(tag, val):
            return [tag, val] if val is not None else [tag]
        if kind != 'define':
            # type is a linkified JsonML refs to documented entities
            mdef.append(self.__frag('type', memberdef['type']))
            if kind != 'enum':
                mdef.append(_txt('definition', memberdef['definition']))
                mdef.append(_txt('argsstring', memberdef['argsstring']))
        # anonymous names keep their @<hash> marker
        mdef.append(['name', memberdef['name']])
        if (memberdef.get('qualifiedname')
                and memberdef['qualifiedname'] != memberdef['name']):
            mdef.append(['qualifiedname', memberdef['qualifiedname']])

        # reimplements / reimplementedby
        md_by_rowid = {m['rowid']: m for m in tables['memberdef']}
        reimpl = sorted(tables.get('reimplements', []),
                        key=lambda r: r['rowid'])
        for r in reimpl:
            if r['memberdef_rowid'] == memberdef['rowid']:
                base = md_by_rowid.get(r['reimplemented_rowid'])
                mdef.append(['reimplements',
                             {'refid': self.__get_refid(
                                 tables['refid'], r['reimplemented_rowid'])},
                             base['name'] if base else ''])
        for r in reimpl:
            if r['reimplemented_rowid'] == memberdef['rowid']:
                sub = md_by_rowid.get(r['memberdef_rowid'])
                mdef.append(['reimplementedby',
                             {'refid': self.__get_refid(
                                 tables['refid'], r['memberdef_rowid'])},
                             sub['name'] if sub else ''])

        # enum values
        if kind == 'enum':
            for ev in self.__enum_values(tables, memberdef['rowid']):
                mdef.append(ev)

        # parameters (functions) - use full param rows joined via memberdef_param
        for mp in tables.get('memberdef_param', []):
            if mp['memberdef_id'] != memberdef['rowid']:
                continue
            # look up the full param row
            param = next((p for p in tables.get('param', [])
                          if p['rowid'] == mp['param_id']), None)
            if param is None:
                continue
            # plain text of the type
            type_text = self.__frag_text(param.get('type'))
            # param type is a linkified JsonML
            mdefp = ['param']
            if param.get('type'):
                mdefp.append(self.__frag('type', param['type']))
            if (param.get('declname') and param['declname'] != type_text
                    and type_text != '...'):
                mdefp.append(['declname', param['declname']])
            if param.get('defname'):
                mdefp.append(['defname', param['defname']])
            if param.get('array'):
                mdefp.append(['array', param['array']])
            if param.get('defval'):
                mdefp.append(self.__frag('defval', param['defval']))
            if param.get('briefdescription'):
                mdefp.append(self.__doc_child('briefdescription',
                                              param['briefdescription']))
            mdef.append(mdefp)

        # initializer (define/variable) is a linkified JsonML
        if memberdef['initializer']:
            mdef.append(self.__frag('initializer', memberdef['initializer']))
        # exception specification follows the initializer
        if memberdef.get('exceptions'):
            mdef.append(self.__frag('exceptions', memberdef['exceptions']))
        # satisfies/verifies
        mdef.extend(self.__requirement_refs(tables, memberdef['rowid']))

        mdef.append(self.__doc_child('briefdescription',
                                     memberdef['briefdescription']))
        mdef.append(self.__doc_child('detaileddescription',
                                     memberdef['detaileddescription']))
        mdef.append(self.__doc_child('inbodydescription',
                                     memberdef['inbodydescription']))

        loc = {
            "column": memberdef['defcolumn'],
            "file": self.__get_file_name(memberdef['deffile_id']),
            "line": memberdef['defline'],
        }
        # body location is only present when the member has a body
        if memberdef['bodystart'] is not None and memberdef['bodystart'] != 0:
            loc["bodystart"] = memberdef['bodystart']
            loc["bodyend"] = memberdef['bodyend']
            loc["bodyfile"] = self.__get_file_name(memberdef['bodyfile_id'])
        # decl location only when a separate declaration exists
        if memberdef['declline'] is not None:
            loc["declcolumn"] = memberdef['declcolumn']
            loc["declfile"] = self.__get_file_name(memberdef['declfile_id'])
            loc["declline"] = memberdef['declline']
        mdef.append(["location", loc])
        return mdef

    def sql2jsonml(self):
        if not self.__open_db():
            return None
        doxygen_lang = "en-US"
        try:
            r = self.conn.execute("select * from meta").fetchone()
            self.doxygen_version = r['doxygen_version']
            # use the persisted ISO language code, mirrors XML xml:lang
            if 'doxygen_lang' in r and r['doxygen_lang']:
                doxygen_lang = r['doxygen_lang']
        except self.sqlite3.OperationalError as e:
            print(f"SQL_ERROR:{e}", file=sys.stderr)
            return None
        out_root = ["doxygen", {"version": self.doxygen_version,
                                "xml:lang": doxygen_lang}]
        r = []
        prot_tbl = ['public', 'protected', 'private', 'package']
        virt_tbl = ['non-virtual', 'virtual', 'pure-virtual']
        try:
            r = self.conn.execute("select * from compounddef").fetchall()
        except self.sqlite3.OperationalError as e:
            print(f"SQL_ERROR:{e}", file=sys.stderr)
            return None

        tables = self.__db2dict()
        for includes in tables['includes']:
            print(f"includes:{includes}")
        # emit compounds in generation order (index.xml order); rowid
        # follows refid creation
        compound_rows = sorted(tables['compounddef'],
                               key=lambda c: (c.get('seq') is None,
                                              c.get('seq') or 0, c['rowid']))
        # compoundindex lists every generated compound in index.xml order
        # (aliases repeat)
        cindex = tables.get('compoundindex', [])
        if cindex:
            cd_by_rowid = {c['rowid']: c for c in tables['compounddef']}
            compound_rows = [cd_by_rowid[ci['compounddef_rowid']]
                             for ci in sorted(cindex, key=lambda r: r['rowid'])
                             if ci['compounddef_rowid'] in cd_by_rowid]
        for compounddef in compound_rows:
            print(f"compounddef:{compounddef}")
            cdef = ['compounddef']
            o = {}
            o['id'] = self.__get_refid(tables['refid'], compounddef['rowid'])
            o['kind'] = compounddef['kind']
            if ('language' in compounddef
                    and compounddef['language'] is not None):
                o['language'] = compounddef['language']
            if 'prot' in compounddef and compounddef['prot'] is not None:
                o['prot'] = prot_tbl[compounddef['prot']]
            # class modifiers / inline namespace are written only when set
            # (ref: C# ref struct)
            for flag in ('final', 'sealed', 'abstract', 'ref', 'inline'):
                if compounddef.get(flag):
                    o[flag] = 'yes'
            cdef.append(o)
            # compound name as is, including an anonymous ::@hash scope
            # (upstream xmlgen.cpp)
            cname = compounddef['name']
            cdef.append(['compoundname', cname])
            # set kind_val early so title check below can use it
            kind_val = compounddef['kind']
            outer_id = compounddef['rowid']
            if kind_val == 'requirements':
                # generateXMLForRequirements: compoundname + requirementslist
                # only
                if compounddef.get('requirementslist'):
                    cdef.append(self.__xslt_norm(
                        self.json.loads(compounddef['requirementslist'])))
                out_root.append(cdef)
                continue
            # legacy DB without compoundindex: skip external class-like
            # compounds
            if not cindex and kind_val in self._CLASS_KINDS:
                has_body = bool(compounddef.get('bodystart'))
                has_members = any(
                    cm['compounddef_rowid'] == outer_id
                    for cm in tables.get('compoundmembers', []))
                if not has_body and not has_members:
                    continue
            # emit title only for compound kinds that use it in XML output:
            # pages, groups, and modules have explicit <title> elements;
            # classes/files don't
            _TITLE_KINDS = frozenset(['page', 'group', 'module', 'example',
                                      'requirement'])
            if compounddef.get('title') and kind_val in _TITLE_KINDS:
                if compounddef.get('titlemarkup'):
                    # title parsed as markup, like parseCommentAsXml in
                    # xmlgen.cpp
                    cdef.append(self.__frag('title',
                                            compounddef['titlemarkup']))
                else:
                    cdef.append(['title', compounddef['title']])

            # basecompoundref in base list order; refid only for linkable
            # bases
            bases = sorted((cr for cr in tables.get('compoundref', [])
                            if cr['derived_rowid'] == outer_id),
                           key=lambda cr: (cr.get('base_order') is None,
                                           cr.get('base_order') or 0,
                                           cr['rowid']))
            for cr in bases:
                if cr.get('base_order') is None:
                    continue  # relation only known from the other side
                attrs = {'prot': prot_tbl[cr['prot']],
                         'virt': virt_tbl[cr['virt']]}
                if cr.get('base_linkable'):
                    attrs['refid'] = self.__get_refid(tables['refid'],
                                                      cr['base_rowid'])
                cdef.append(['basecompoundref', attrs,
                             self.__xslt_scalar(cr.get('base_name') or '')])
            # derivedcompoundref in sub-class list order
            subs = sorted((cr for cr in tables.get('compoundref', [])
                           if cr['base_rowid'] == outer_id
                           and cr.get('derived_order') is not None),
                          key=lambda cr: (cr['derived_order'], cr['rowid']))
            for cr in subs:
                attrs = {'refid': self.__get_refid(tables['refid'],
                                                   cr['derived_rowid']),
                         'prot': prot_tbl[cr['prot']],
                         'virt': virt_tbl[cr['virt']]}
                cdef.append(['derivedcompoundref', attrs,
                             self.__xslt_scalar(cr.get('derived_name') or '')])

            # class-like compounds: a single <includes> from the class
            # include info
            if compounddef.get('include_name'):
                inc_attrs = {'local': 'yes' if compounddef.get('include_local')
                             else 'no'}
                if compounddef.get('headerfile_id'):
                    hdr_name = self.__get_file_name(
                        compounddef['headerfile_id'])
                    for cd2 in tables['compounddef']:
                        if (cd2['kind'] == 'file' and
                                self.__get_file_name(cd2['deffile_id']) ==
                                hdr_name):
                            inc_attrs['refid'] = self.__get_refid(
                                tables['refid'], cd2['rowid'])
                            break
                cdef.append(['includes', inc_attrs,
                             compounddef['include_name']])

            # file compounds: one <includes> per #include edge of this file
            for inc in (tables.get('includes', [])
                        if kind_val == 'file' else []):
                src_name = self.__get_file_name(inc['src_id'])
                dst_name = self.__get_file_name(inc['dst_id'])
                def_name = self.__get_file_name(compounddef['deffile_id'])
                if src_name == def_name and dst_name:
                    local_str = 'yes' if inc['local'] else 'no'
                    # resolve refid of the dst file if it is a known file
                    # compounddef
                    dst_refid = None
                    for cd2 in tables['compounddef']:
                        if (cd2['kind'] == 'file' and
                                self.__get_file_name(cd2['deffile_id']) ==
                                dst_name):
                            dst_refid = self.__get_refid(tables['refid'],
                                                         cd2['rowid'])
                            break
                    if dst_refid:
                        cdef.append(['includes',
                                     {'local': local_str, 'refid': dst_refid},
                                     dst_name])
                    elif kind_val == 'file':
                        # file compounds always emit includes, even for
                        # undocumented targets
                        cdef.append(['includes', {'local': local_str},
                                     dst_name])

            # file compounds: one <includedby> per file that includes this one
            if kind_val == 'file':
                def_name = self.__get_file_name(compounddef['deffile_id'])
                for inc in sorted(tables.get('includes', []),
                                  key=lambda r: r['rowid']):
                    if self.__get_file_name(inc['dst_id']) != def_name:
                        continue
                    src_name = self.__get_file_name(inc['src_id'])
                    if not src_name:
                        continue
                    ib_attrs = {'local': 'yes' if inc['local'] else 'no'}
                    # refid only when the including file is a known file
                    # compound
                    for cd2 in tables['compounddef']:
                        if (cd2['kind'] == 'file' and
                                self.__get_file_name(cd2['deffile_id']) ==
                                src_name):
                            ib_attrs['refid'] = self.__get_refid(
                                tables['refid'], cd2['rowid'])
                            break
                    cdef.append(['includedby', ib_attrs, src_name])

            # include / included-by graphs as stored by sqlite3gen
            for gtag in ('incdepgraph', 'invincdepgraph'):
                g = self.__graph(gtag, compounddef.get(gtag))
                if g:
                    cdef.append(g)

            # emit inner* elements from contains table (before sectiondefs)
            # map compound kind to XML element name
            _INNER_ELEM = {
                'class': 'innerclass', 'struct': 'innerclass',
                'interface': 'innerclass', 'exception': 'innerclass',
                'protocol': 'innerclass', 'category': 'innerclass',
                'service': 'innerclass', 'singleton': 'innerclass',
                'union': 'innerclass', 'enum': 'innerclass',
                'type': 'innerclass',
                'namespace': 'innernamespace',
                'group': 'innergroup',
                'file': 'innerfile',
                'dir': 'innerdir',
                'page': 'innerpage', 'example': 'innerpage',
            }
            for ct in tables.get('contains', []):
                if ct['outer_rowid'] != outer_id:
                    continue
                inner = next((cd2 for cd2 in tables['compounddef']
                              if cd2['rowid'] == ct['inner_rowid']), None)
                if inner is None:
                    continue
                inner_refid = self.__get_refid(tables['refid'], inner['rowid'])
                inner_kind = inner['kind']
                elem = _INNER_ELEM.get(inner_kind, 'inner' + inner_kind)
                attrs = {'refid': inner_refid}
                if ct.get('inline'):
                    attrs['inline'] = 'yes'
                # innerclass needs prot attribute
                if elem == 'innerclass':
                    attrs['prot'] = prot_tbl[inner['prot']
                                             if inner['prot'] is not None
                                             else 0]
                # innergroup/innerpage text is the title
                # (writeInnerGroups/writeInnerPages)
                # name as seen from this scope (differs for inline namespace
                # aliases)
                inner_text = ct.get('inner_name') or inner['name']
                # parsed title markup (innerpage from contains, innergroup
                # from the group compounddef)
                inner_markup = None
                if elem == 'innerpage' and 'inner_name' in ct:
                    # page title, as writeInnerPages
                    inner_text = ct['inner_name'] or ''
                    inner_markup = ct.get('inner_markup')
                elif (elem in ('innergroup', 'innerpage')
                      and inner.get('title')):
                    inner_text = inner['title']
                    inner_markup = inner.get('titlemarkup')
                if inner_markup:
                    node = self.__frag(elem, inner_markup)
                    node.insert(1, attrs)
                else:
                    node = [elem, attrs]
                    if inner_text:
                        node.append(self.__xslt_scalar(inner_text))
                cdef.append(node)

            # concept definition and its parts follow the templateparamlist
            # (generateXMLForConcept)
            concept_tail = []
            if kind_val == 'concept':
                concept_tail.append(self.__frag(
                    'initializer', compounddef.get('initializer')))
                if compounddef.get('conceptparts'):
                    concept_tail.append(self.__xslt_norm(
                        self.json.loads(compounddef['conceptparts'])))

            # page table of contents follows the innerpage list
            if compounddef.get('tableofcontents'):
                cdef.append(self.__xslt_norm(
                    self.json.loads(compounddef['tableofcontents'])))

            # templateparamlist follows the inner* elements, before the
            # sectiondefs
            tpl = self.__templateparamlist(tables, outer_id)
            if tpl:
                cdef.append(tpl)
            cdef.extend(concept_tail)

            # group those members by section kind; compoundmembers rows of
            # this compound are inserted in its own section order
            # (insertSection), which the XML follows
            md_by_rowid = {m['rowid']: m for m in tables['memberdef']}
            my_cm_rows = sorted((cm for cm in tables.get('compoundmembers', [])
                                 if cm['compounddef_rowid'] == outer_id),
                                key=lambda r: r['rowid'])
            sd_by_rowid = {s['rowid']: s for s in tables.get('sectiondef', [])}
            # the db has sectiondef_rowid: members without one are inherited
            # only (no legacy fallback)
            use_sections = any('sectiondef_rowid' in cm
                               for cm in tables.get('compoundmembers', []))
            sec_members = {}   # section key -> [memberdef row, ...]
            for cm_row in my_cm_rows:
                memberdef = md_by_rowid.get(cm_row['memberdef_rowid'])
                if memberdef is None or memberdef['kind'] == 'enumvalue':
                    continue
                if use_sections:
                    # members without a section are inherited /
                    # listofallmembers-only
                    if not cm_row.get('sectiondef_rowid'):
                        continue
                    sk = cm_row['sectiondef_rowid']
                else:
                    # legacy DB fallback: derive the section kind from the
                    # member
                    sk = self.__compute_section_kind(
                        kind_val, memberdef['kind'],
                        cm_row['prot'], memberdef.get('static', 0))
                sec_members.setdefault(sk, []).append(memberdef)
            # a grouped member's refid is <group refid>_1<anchor>
            # outside its group the XML writes only a <member refid kind><name>
            # stub (groupMember in generateXMLForMember)
            group_refids = [self.__get_refid(tables['refid'], g['rowid'])
                            for g in tables['compounddef']
                            if g['kind'] == 'group']
            # sectiondefs in insertion order (rowid), same as the XML
            # generation order
            sec_keys = (sorted(sec_members.keys()) if use_sections
                        else list(sec_members.keys()))
            for sk in sec_keys:
                members = sec_members[sk]
                if use_sections:
                    sd = sd_by_rowid.get(sk, {})
                    sdef = ['sectiondef', {'kind': sd.get('kind', '')}]
                    # header is plain text, description is a doc block
                    # (generateXMLSection)
                    if sd.get('header'):
                        sdef.append(['header',
                                     self.__xslt_scalar(sd['header'])])
                    if sd.get('description'):
                        sdef.append(self.__doc_child('description',
                                                     sd['description']))
                else:
                    sdef = ['sectiondef', {'kind': sk}]
                for memberdef in members:
                    member_refid = self.__get_refid(
                        tables['refid'], memberdef['rowid']) or ''
                    if kind_val != 'group' and any(
                            member_refid.startswith(g + '_1')
                            for g in group_refids):
                        # anonymous @hash names are kept
                        stub_name = [memberdef['name']]
                        sdef.append(['member',
                                     {'kind': self.__member_kind(
                                         memberdef['kind']),
                                      'refid': member_refid},
                                     ['name'] + stub_name])
                    else:
                        sdef.append(self.__memberdef_jsonml(tables, memberdef))
                cdef.append(sdef)

            if kind_val == 'requirement':
                pass  # generateXMLForRequirement writes no briefdescription
            elif compounddef['briefdescription']:
                try:
                    _json_str = ('["briefdescription", %s]'
                                 % compounddef['briefdescription'])
                    _json = self.json.loads(_json_str)
                    cdef.append(_json)
                except ValueError as e:
                    print(f"ERROR:{e}", file=sys.stderr)
                    print(compounddef['briefdescription'])
            else:
                cdef.append(['briefdescription'])
            if compounddef['detaileddescription']:
                try:
                    _json_str = ('["detaileddescription", %s]'
                                 % compounddef['detaileddescription'])
                    _json = self.json.loads(_json_str)
                    cdef.append(_json)
                except ValueError as e:
                    print(f"ERROR:{e}", file=sys.stderr)
                    print(compounddef['detaileddescription'])
            else:
                cdef.append(['detaileddescription'])
            # inheritance / collaboration graphs as stored by sqlite3gen
            for gtag in ('inheritancegraph', 'collaborationgraph'):
                g = self.__graph(gtag, compounddef.get(gtag))
                if g:
                    cdef.append(g)

            # satisfies/verifies before location
            cdef.extend(self.__requirement_refs(tables, outer_id))

            fname = self.__get_file_name(compounddef['deffile_id'])
            location = {"file": fname}
            # files, pages, examples, dirs omit line/column in the XML
            # reference
            if (kind_val == 'requirement'
                    and compounddef['defline'] is not None):
                location["line"] = compounddef['defline']  # file + line only
            if compounddef['kind'] not in ('file', 'page', 'example', 'dir',
                                           'requirement'):
                if compounddef['defcolumn'] is not None:
                    location["column"] = compounddef['defcolumn']
                if compounddef['defline'] is not None:
                    location["line"] = compounddef['defline']
            # body location for class/struct/etc.
            if compounddef.get('bodystart') and compounddef.get('bodyfile_id'):
                location["bodystart"] = compounddef['bodystart']
                location["bodyend"] = compounddef['bodyend']
                location["bodyfile"] = self.__get_file_name(
                    compounddef['bodyfile_id'])
            # generateXMLForGroup writes no <location>
            if kind_val != 'group':
                cdef.append(["location", location])
            # listofallmembers: present for class-like compounds
            # with member entries
            class_kinds = {'class', 'struct', 'interface',
                           'exception', 'protocol', 'category',
                           'service', 'singleton', 'union', 'type'}
            if compounddef['kind'] in class_kinds:
                lom = ["listofallmembers"]
                prot_tbl2 = ['public', 'protected', 'private', 'package']
                virt_tbl2 = ['non-virtual', 'virtual', 'pure-virtual']
                lom_rows = []
                for cm in tables.get('compoundmembers', []):
                    if cm['compounddef_rowid'] != outer_id:
                        continue
                    md = next((m for m in tables['memberdef']
                               if m['rowid'] == cm['memberdef_rowid']), None)
                    # listofallmembers = the class member map (rows with a
                    # lomorder), minus anonymous members; without lomorder
                    # (older db) fall back to skipping enum values
                    if md is None or md['name'].startswith('@'):
                        continue
                    if (cm.get('lomorder') is None
                            and md['kind'] == 'enumvalue'):
                        continue
                    mem_refid = self.__get_refid(tables['refid'], md['rowid'])
                    if not mem_refid:
                        continue
                    lom_rows.append((md['name'], cm, md, mem_refid))
                lom_rows.sort(key=lambda t: (t[1].get('lomorder') is None,
                                             t[1].get('lomorder') or 0,
                                             t[0]))
                for name, cm, md, mem_refid in lom_rows:
                    prot_str = prot_tbl2[cm['prot'] if cm['prot'] is not None
                                         else 0]
                    virt_str = virt_tbl2[cm['virt'] if cm['virt'] is not None
                                         else 0]
                    # keeps an anonymous ::@hash scope
                    scope_name = compounddef['name']
                    lom_attrs = {'prot': prot_str, 'refid': mem_refid,
                                 'virt': virt_str}
                    if cm.get('ambiguityscope'):
                        lom_attrs['ambiguityscope'] = cm['ambiguityscope']
                    lom_entry = ['member', lom_attrs,
                                 ['scope', scope_name],
                                 ['name', md['name']]]
                    lom.append(lom_entry)
                cdef.append(lom)
            out_root.append(cdef)
        tst_jsonml = os.path.join(self.test_out, "out", "sql2jsonml.json")
        with open(tst_jsonml, "w") as f:
            print(self.json.dumps(out_root, indent=4, sort_keys=True,
                                  separators=(',', ':')), file=f)
        return tst_jsonml

    def __xsltproc(self, f_xsl, f_xml):
        from lxml import etree
        transform = etree.XSLT(etree.parse(f_xsl))
        doc = etree.parse(f_xml)
        result = transform(doc)
        return str(result)

    def __combine_xml(self):
        f_xsl = os.path.join(self.test_out, "out", "combine.xslt")
        f_xml = os.path.join(self.test_out, "out", "index.xml")
        result = self.__xsltproc(f_xsl, f_xml)
        with open(f_xml, "w") as f:
            print(result, file=f)
        return f_xml

    def xml2jsonml(self):
        ref_jsonml = os.path.join(self.test_out, "out", "combined-index.json")
        with open(ref_jsonml, "w") as f:
            f_xml = self.__combine_xml()
            cdir = os.path.dirname(__file__)
            xml_to_jsonml = os.path.join(cdir, 'xml-to-jsonml.xsl')
            result = self.__xsltproc(xml_to_jsonml, f_xml)
            res_json = self.json.loads(result)
            print(self.json.dumps(res_json, indent=4, sort_keys=True,
                                  separators=(',', ':')), file=f)
        return ref_jsonml
