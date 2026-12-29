#!/usr/bin/env python3

# python script to search through doxygen_sqlite3.db
#
# Permission to use, copy, modify, and distribute this software and its
# documentation under the terms of the GNU General Public License is hereby
# granted. No representations are made about the suitability of this software
# for any purpose. It is provided "as is" without express or implied warranty.
# See the GNU General Public License for more details.
#

import sqlite3
import sys
import os
import argparse
import json
import re


class MemberType:
    Define = "macro definition"
    Function = "function"
    Variable = "variable"
    Typedef = "typedef"
    Enumeration = "enumeration"
    EnumValue = "enumvalue"
    Signal = "signal"
    Slot = "slot"
    Friend = "friend"
    DCOP = "dcop"
    Property = "property"
    Event = "event"
    File = "file"


class Finder:
    def __init__(self, cn, name, use_regexp, row_type=str):
        self.cn = cn
        self.name = name
        self.use_regexp = use_regexp
        self.row_type = row_type

    def __match(self, row):
        if self.row_type is int:
            return " rowid=?"
        else:
            if self.use_regexp is True:
                return " REGEXP (?,%s)" % row
            else:
                return " %s=?" % row

    def __file_name(self, deffile_id):
        if self.cn.execute("SELECT COUNT(*) FROM path WHERE rowid=?",
                           [deffile_id]).fetchone()[0] > 1:
            print(f"WARNING: non-uniq fileid [{deffile_id}]. Considering only the first match.", file=sys.stderr)

        for r in self.cn.execute("SELECT * FROM path WHERE rowid=?",
                                 [deffile_id]).fetchall():
            return r['name']

        return ""

    def __file_id(self, name):
        if self.cn.execute("SELECT COUNT(*) FROM path WHERE"
                           + self.__match("name"),
                           [name]).fetchone()[0] > 1:
            print(f"WARNING: non-uniq file name [{name}]. Considering only the first match.", file=sys.stderr)

        for r in self.cn.execute("SELECT rowid FROM path WHERE"
                                 + self.__match("name"),
                                 [name]).fetchall():
            return r[0]

        return -1

    def base_class(self):
        o = []
        c = self.cn.execute('SELECT compounddef.name FROM compounddef'
                            ' JOIN compoundref ON'
                            ' compounddef.rowid=compoundref.base_rowid'
                            ' WHERE compoundref.derived_rowid'
                            ' IN (SELECT rowid FROM compounddef WHERE'
                            + self.__match("name") + ')',
                            [self.name])
        for r in c.fetchall():
            item = {}
            item['name'] = r['name']
            o.append(item)
        return o

    def compound_members(self):
        o = []
        c = self.cn.execute('SELECT * FROM memberdef'
                            ' WHERE'+self.__match("scope"), [self.name])
        for r in c.fetchall():
            item = {}
            item['name'] = r['name']
            item['definition'] = r['definition']
            item['argsstring'] = r['argsstring']
            item['deffile'] = self.__file_name(r['deffile_id'])
            item['defline'] = r['defline']
            item['detaileddescription'] = r['detaileddescription']
            o.append(item)
        return o

    def file(self):
        o = []
        for r in self.cn.execute("SELECT rowid,name FROM path WHERE"
                                 + self.__match("name"),
                                 [self.name]).fetchall():
            item = {}
            item['name'] = r['name']
            item['id'] = r['rowid']
            o.append(item)
        return o

    def file_members(self):
        o = []
        seen = set()
        fid = self.__file_id(self.name)
        c = self.cn.execute('SELECT * FROM memberdef'
                            ' WHERE deffile_id=? OR bodyfile_id=?', [fid, fid])
        for r in c.fetchall():
            if r['rowid'] in seen:
                continue
            seen.add(r['rowid'])
            item = {}
            item['name'] = r['name']
            item['kind'] = r['kind']
            item['defline'] = r['defline']
            item['detaileddescription'] = r['detaileddescription']
            item['briefdescription'] = r['briefdescription']
            o.append(item)
        c = self.cn.execute('SELECT * FROM compounddef'
                            ' WHERE deffile_id=? OR bodyfile_id=?', [fid, fid])
        for r in c.fetchall():
            item = {}
            item['name'] = r['name']
            item['kind'] = r['kind']
            item['detaileddescription'] = r['detaileddescription']
            item['briefdescription'] = r['briefdescription']
            o.append(item)
        return o

    def function(self):
        o = []
        c = self.cn.execute('SELECT * FROM memberdef'
                            ' WHERE'+self.__match("name")+' AND kind=?',
                            [self.name, MemberType.Function])
        for r in c.fetchall():
            item = {}
            item['name'] = r['name']
            item['definition'] = r['definition']
            item['argsstring'] = r['argsstring']
            item['type'] = r['type']
            item['deffile'] = self.__file_name(r['deffile_id'])
            item['defline'] = r['defline']
            item['detaileddescription'] = r['detaileddescription']
            o.append(item)
        return o

    def includees(self):
        o = []
        fid = self.__file_id(self.name)
        c = self.cn.execute('SELECT * FROM includes WHERE src_id=?', [fid])
        for r in c.fetchall():
            item = {}
            item['name'] = self.__file_name(r['dst_id'])
            o.append(item)
        return o

    def includers(self):
        o = []
        fid = self.__file_id(self.name)
        c = self.cn.execute('SELECT * FROM includes WHERE dst_id=?', [fid])
        for r in c.fetchall():
            item = {}
            item['name'] = self.__file_name(r['src_id'])
            o.append(item)
        return o

    def is_referencing(self):
        o = []
        cur = self.cn.cursor()
        cur.execute("SELECT rowid FROM memberdef WHERE"
                    + self.__match("name"), [self.name])
        rowids = cur.fetchall()

        if len(rowids) == 0:
            return o

        rowid = rowids[0]['rowid']
        cur = self.cn.cursor()

        for info in cur.execute("SELECT * FROM xrefs WHERE dst_rowid=?",
                                [rowid]):
            item = {}
            cur = self.cn.cursor()
            for i2 in cur.execute("SELECT * FROM memberdef WHERE rowid=?",
                                  [info['src_rowid']]):
                item['file'] = self.__file_name(i2['bodyfile_id'])
                item['name'] = i2['name']
                item['bodystart'] = i2['bodystart']
                item['bodyend'] = i2['bodyend']

            o.append(item)
        return o

    def macro_definition(self):
        o = []
        c = self.cn.execute('SELECT * FROM memberdef'
                            ' WHERE'+self.__match("name")+' AND kind=?',
                            [self.name, MemberType.Define])
        for r in c.fetchall():
            item = {}
            item['name'] = r['name']
            if r['argsstring']:
                item['argsstring'] = r['argsstring']
            item['definition'] = r['initializer']
            item['deffile'] = self.__file_name(r['deffile_id'])
            item['defline'] = r['defline']
            o.append(item)
        return o

    def referenced_by(self):
        o = []
        cur = self.cn.cursor()
        cur.execute("SELECT rowid FROM memberdef WHERE"
                    + self.__match("name"), [self.name])
        rowids = cur.fetchall()

        if len(rowids) == 0:
            return o

        rowid = rowids[0]['rowid']
        cur = self.cn.cursor()

        for info in cur.execute("SELECT * FROM xrefs WHERE src_rowid=?",
                                [rowid]):
            item = {}
            cur = self.cn.cursor()
            for i2 in cur.execute("SELECT * FROM memberdef WHERE rowid=?",
                                  [info['dst_rowid']]):
                item['file'] = self.__file_name(i2['bodyfile_id'])
                item['name'] = i2['name']
                item['bodystart'] = i2['bodystart']
                item['bodyend'] = i2['bodyend']
            o.append(item)
        return o

    def sub_class(self):
        o = []
        c = self.cn.execute('SELECT compounddef.name FROM compounddef'
                            ' JOIN compoundref ON'
                            ' compounddef.rowid=compoundref.derived_rowid'
                            ' WHERE compoundref.base_rowid IN'
                            ' (SELECT rowid FROM compounddef WHERE'
                            + self.__match("name") + ')', [self.name])
        for r in c.fetchall():
            item = {}
            item['name'] = r['name']
            o.append(item)
        return o

    def typedef(self):
        o = []
        c = self.cn.execute('SELECT * FROM memberdef'
                            ' WHERE'+self.__match("name")+' AND kind=?',
                            [self.name, MemberType.Typedef])
        for r in c.fetchall():
            item = {}
            item['name'] = r['name']
            item['definition'] = r['definition']
            item['deffile'] = self.__file_name(r['deffile_id'])
            item['defline'] = r['defline']
            item['briefdescription'] = r['briefdescription']
            item['detaileddescription'] = r['detaileddescription']
            o.append(item)
        return o

    def variable(self):
        o = []
        c = self.cn.execute('SELECT * FROM memberdef'
                            ' WHERE'+self.__match("name")+' AND kind=?',
                            [self.name, MemberType.Variable])
        for r in c.fetchall():
            item = {}
            item['name'] = r['name']
            item['definition'] = r['definition']
            item['deffile'] = self.__file_name(r['deffile_id'])
            item['defline'] = r['defline']
            item['rowid'] = r['rowid']
            o.append(item)
        return o

    def params(self):
        o = []
        c = self.cn.execute('SELECT rowid FROM memberdef'
                            ' WHERE'+self.__match("name"), [self.name])
        for r in c.fetchall():
            item = {}
            item['id'] = r['id']
            o.append(item)
        return o

    def struct(self):
        o = []
        c = self.cn.execute('SELECT * FROM compounddef'
                            ' WHERE'+self.__match("name"), [self.name])
        for r in c.fetchall():
            item = {}
            item['name'] = r['name']
            item['kind'] = r['kind']
            item['deffile'] = self.__file_name(r['deffile_id'])
            item['defline'] = r['defline']
            o.append(item)
        return o

    def any(self):
        o = []
        # is it in memberdef ?
        if self.cn.execute('SELECT count(*) from memberdef'
                           ' WHERE'+self.__match("name"),
                           [self.name]).fetchone()[0] > 0:
            c = self.cn.execute('SELECT * FROM memberdef'
                                ' WHERE'+self.__match("name"), [self.name])
            for r in c.fetchall():
                item = {}
                item['name'] = r['name']
                item['kind'] = r['kind']
                item['definition'] = r['definition']
                item['deffile'] = self.__file_name(r['deffile_id'])
                item['defline'] = r['defline']
                o.append(item)
        # is it in compounddef ?
        if self.cn.execute('SELECT count(*) from compounddef'
                           ' WHERE'+self.__match("name"),
                           [self.name]).fetchone()[0] > 0:
            c = self.cn.execute('SELECT * FROM compounddef'
                                ' WHERE'+self.__match("name"), [self.name])
            for r in c.fetchall():
                item = {}
                item['name'] = r['name']
                item['kind'] = r['kind']
                item['deffile'] = self.__file_name(r['deffile_id'])
                item['defline'] = r['defline']
                o.append(item)
        return o

    def find(self, str_kind):
        request_processors = {
            "base-class":       self.base_class,
            "compound-members": self.compound_members,
            "file":             self.file,
            "file-members":     self.file_members,
            "function":         self.function,
            "includees":        self.includees,
            "includers":        self.includers,
            "is-referencing":   self.is_referencing,
            "macro-definition": self.macro_definition,
            "referenced-by":    self.referenced_by,
            "sub-class":        self.sub_class,
            "typedef":          self.typedef,
            "variable":         self.variable,
            "params":           self.params,
            "struct":           self.struct,
            "any":              self.any,
        }
        return request_processors[str_kind]()


def open_db(dbname=None):
    # case-insensitive sqlite regexp function
    def re_fn(expr, item):
        if item is None:
            return None
        reg = re.compile(expr, re.I)
        return reg.search(item) is not None

    if dbname is None:
        dbname = "sqlite3/doxygen_sqlite3.db"

    if not os.path.isfile(dbname):
        print(f"failed to open {dbname}", file=sys.stderr)
        return None

    conn = sqlite3.connect(dbname)
    conn.execute('PRAGMA temp_store = MEMORY;')
    conn.row_factory = sqlite3.Row
    conn.create_function("REGEXP", 2, re_fn)
    return conn


def serve_cli():
    identifier = None
    j = {}

    parser = argparse.ArgumentParser()
    parser.add_argument('-d',
                        '--dbname',
                        action='store',
                        help='Use database <D> for queries.'
                        )
    parser.add_argument('-r',
                        '--regex',
                        action='store_true',
                        help='Treat <identifier> as a regular expression.'
                        )
    parser.add_argument('-k',
                        '--kind',
                        choices=['base-class',
                                 'compound-members',
                                 'file',
                                 'file-members',
                                 'function',
                                 'includees',
                                 'includers',
                                 'is-referencing',
                                 'macro-definition',
                                 'referenced-by',
                                 'sub-class',
                                 'typedef',
                                 'variable',
                                 'params',
                                 'struct',
                                 'any'
                                 ],
                        action='store',
                        default='any',
                        help='Do a search for this kind of <indentifier>.'
                        )
    (args, identifier) = parser.parse_known_args()

    cn = open_db(args.dbname)
    if not cn:
        return

    if args.kind:
        if not identifier:
            parser.print_help()
            sys.exit(1)
        j = Finder(cn, identifier[0], args.regex).find(args.kind)
    else:
        parser.print_help()

    print(json.dumps(j, indent=4))


def main():
    serve_cli()


if __name__ == '__main__':
    main()
