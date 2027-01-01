/******************************************************************************
 * Permission to use, copy, modify, and distribute this software and its
 * documentation under the terms of the GNU General Public License is hereby
 * granted. No representations are made about the suitability of this software
 * for any purpose. It is provided "as is" without express or implied warranty.
 * See the GNU General Public License for more details.
 *
 * Documents produced by Doxygen are derivative works derived from the
 * input used in their production; they are not affected by this license.
 *
 */

#include "jsonmldocvisitor.h"
#include "textstream.h"
#include "htmlentity.h"
#include "emoji.h"
#include "message.h"
#include "util.h"
#include "config.h"
#include "outputlist.h"
#include "parserintf.h"
#include "filedef.h"
#include "fileinfo.h"
#include "codefragment.h"
#include "doxygen.h"

class JsonMLCodeGenerator : public OutputCodeIntf
{
  public:
    JsonMLCodeGenerator(JsonMLDocVisitor *v) : m_v(v) {}

    OutputType type() const override { return OutputType::XML; }
    std::unique_ptr<OutputCodeIntf> clone() override { return std::make_unique<JsonMLCodeGenerator>(*this); }

    void codify(const DString &text) override
    {
      if (m_hide) { m_col=updateColumnCount(text.data(),m_col); return; } // stripped comment: only track column
      startNormalHL();
      writeCodeString(text);
    }
    // comment stripping, same semantics as XMLCodeGenerator
    void stripCodeComments(bool b) override { m_stripCodeComments = b; }
    void startSpecialComment() override { m_hide = m_stripCodeComments; }
    void endSpecialComment() override { m_hide = false; }
    void setStripIndentAmount(size_t amount) override { m_stripIndentAmount = amount; }
    void writeCodeLink(CodeSymbolType,
                       const DString &ref,const DString &file,
                       const DString &anchor,const DString &name,
                       const DString &tooltip) override
    {
      if (m_hide) return; // inside a stripped special comment
      startNormalHL();
      m_v->json_array_start();
      m_v->json_string("ref");
      bool first=true;
      DString refId = file;
      if (!anchor.empty()) refId += "_1"+anchor;
      m_v->json_attr(first,"refid",refId);
      m_v->json_attr(first,"kindref",anchor.empty() ? "compound" : "member");
      if (!ref.empty())     m_v->json_attr(first,"external",ref);
      if (!tooltip.empty()) m_v->json_attr(first,"tooltip",tooltip);
      m_v->json_object_end();
      m_v->json_string_start();
      m_v->filter(name);
      m_v->json_array_end();
      m_col+=name.length();
    }
    void writeTooltip(const DString &, const DocLinkInfo &, const DString &,
                      const DString &, const SourceLinkInfo &, const SourceLinkInfo &) override {}
    void startCodeLine(int) override
    {
      m_col=0;
      if (m_hide) return; // whole line is inside a stripped comment
      m_v->json_array_start();
      m_v->json_string("codeline");
      bool first=true;
      if (m_lineNumber!=-1)
      {
        m_v->json_attr(first,"lineno",DString().setNum(m_lineNumber));
        if (!m_refId.empty())
        {
          m_v->json_attr(first,"refid",m_refId);
          m_v->json_attr(first,"refkind",m_isMemberRef ? "member" : "compound");
        }
        if (!m_external.empty()) m_v->json_attr(first,"external",m_external);
      }
      if (!first) m_v->json_object_end();
      m_insideCodeLine=true;
      m_col=0;
    }
    void endCodeLine() override
    {
      if (!m_insideCodeLine) { m_lineNumber=-1; m_refId.clear(); m_external.clear(); return; } // line was not opened (hidden)
      if (!m_insideSpecialHL && !m_normalHLNeedStartTag)
      {
        m_v->json_array_end();
        m_normalHLNeedStartTag=true;
      }
      m_v->json_array_end();
      m_lineNumber = -1;
      m_refId.clear();
      m_external.clear();
      m_insideCodeLine=false;
    }
    void startFontClass(const DString &colorClass) override
    {
      if (m_hide) return; // no empty highlight for stripped comments
      if (m_insideCodeLine && !m_insideSpecialHL && !m_normalHLNeedStartTag)
      {
        m_v->json_array_end();
        m_normalHLNeedStartTag=true;
      }
      startHighlight(colorClass);
      m_insideSpecialHL=true;
    }
    void endFontClass() override
    {
      if (!m_insideSpecialHL) return; // highlight was not opened (hidden)
      m_v->json_array_end();
      m_insideSpecialHL=false;
    }
    void writeCodeAnchor(const DString &) override {}
    void writeLineNumber(const DString &extRef,const DString &compId,
                         const DString &anchorId,int l,bool) override
    {
      m_lineNumber = l;
      if (!compId.empty())
      {
        m_refId=compId;
        if (!anchorId.empty()) m_refId+=DString("_1")+anchorId;
        m_isMemberRef = anchorId!=nullptr;
        if (!extRef.empty()) m_external=extRef;
      }
    }
    void startCodeFragment(const DString &) override
    {
      m_v->json_array_start();
      m_v->json_string("programlisting");
    }
    void endCodeFragment(const DString &) override
    {
      m_v->json_array_end();
    }
    void startFold(int,const DString &,const DString &) override {}
    void endFold() override {}

  private:
    void startHighlight(const DString &cls)
    {
      m_v->json_array_start();
      m_v->json_string("highlight");
      bool first=true;
      m_v->json_attr(first,"class",cls);
      m_v->json_object_end();
    }
    void startNormalHL()
    {
      // implicit <highlight class="normal"> for text outside a font class
      if (m_insideCodeLine && !m_insideSpecialHL && m_normalHLNeedStartTag)
      {
        startHighlight("normal");
        m_normalHLNeedStartTag=false;
      }
    }
    void writeSp()
    {
      m_v->json_array_start();
      m_v->json_string("sp");
      m_v->json_array_end();
    }
    void writeCodeString(const DString &str)
    {
      if (str.empty()) return;
      const char *s = str.data();
      char c=0;
      while ((c=*s++))
      {
        switch(c)
        {
          case '\t':
            {
              int tabSize = Config_getInt(TAB_SIZE);
              int spacesToNextTabStop = tabSize - static_cast<int>(m_col%tabSize);
              while (spacesToNextTabStop--)
              {
                if (m_col>=m_stripIndentAmount) writeSp(); // drop stripped indent
                m_col++;
              }
            }
            break;
          case ' ':  if (m_col>=m_stripIndentAmount) writeSp(); m_col++; break; // drop stripped indent
          case '\n': m_col++; break;
          case  1: case  2: case  3: case  4: case  5: case  6: case  7: case  8:
          case 11: case 12: case 13: case 14: case 15: case 16: case 17: case 18:
          case 19: case 20: case 21: case 22: case 23: case 24: case 25: case 26:
          case 27: case 28: case 29: case 30: case 31:
            {
              m_v->json_array_start();
              m_v->json_string("sp");
              bool first=true;
              m_v->json_attr(first,"value",DString().setNum(static_cast<int>(c)));
              m_v->json_object_end();
              m_v->json_array_end();
            }
            break;
          case '\\': m_v->json_string_start(); m_v->m_tmpstr.append("\\\\"); m_col++; break;
          case '"':  m_v->json_string_start(); m_v->m_tmpstr.append("\\\""); m_col++; break;
          default:
            m_v->json_string_start();
            m_v->m_tmpstr.append(c);
            if ((static_cast<unsigned char>(c)&0xC0)!=0x80) m_col++;
            break;
        }
      }
    }

    JsonMLDocVisitor *m_v;
    int m_lineNumber = -1;
    DString m_refId;
    DString m_external;
    bool m_isMemberRef = false;
    size_t m_col = 0;
    bool m_insideCodeLine = false;
    bool m_normalHLNeedStartTag = true;
    bool m_insideSpecialHL = false;
    bool m_stripCodeComments = false;
    bool m_hide = false;
    size_t m_stripIndentAmount = 0;
};

JsonMLDocVisitor::JsonMLDocVisitor(DString &t, const DString &langExt)
      : m_insideString(false)
      , m_hide(false)
      , m_lvl(0)
      , m_sectionLevel(0)
      , m_ic(0)
      , m_t(t)
      , m_langExt(langExt)
      , m_ci(std::make_unique<OutputCodeList>())
{
  m_ci->add<JsonMLCodeGenerator>(this);
}

JsonMLDocVisitor::~JsonMLDocVisitor() = default;

void JsonMLDocVisitor::writeCodeListing(const DString &scopeName, const DString &code)
{
  auto intf=Doxygen::parserManager->getCodeParser(".cpp");
  intf->resetCodeParserState();
  m_ci->startCodeFragment("DoxyCode"); // opens ["programlisting"
  intf->parseCode(*m_ci,scopeName,code,SrcLangExt::Cpp,false,CodeParserOptions());
  m_ci->endCodeFragment("DoxyCode");
}

static bool isXsltNumber(const DString &v)
{
  if (v.empty()) return false;
  if (v=="true" || v=="false" || v=="null") return true;
  if (v.at(0)=='0' && v!="0") return false;  // XSLT quotes leading zeros
  if (v.at(v.length()-1)=='.') return false; // and trailing dot
  uint32_t i=0;
  if (v.at(i)=='-') i++;
  if (i>=v.length() || !isdigit(v.at(i))) return false;
  if (v.at(i)=='0' && i+1<v.length() && isdigit(v.at(i+1))) return false;
  while (i<v.length() && isdigit(v.at(i))) i++;
  if (i<v.length() && v.at(i)=='.')
  {
    i++;
    if (i>=v.length()) return false;
    while (i<v.length() && isdigit(v.at(i))) i++;
  }
  return i==v.length();
}


/// attribute value encoded the same way as the XSLT reference
void JsonMLDocVisitor::json_value(const DString &v)
{
  bool numeric = isXsltNumber(v);
  if (!numeric) m_t.append('"');
  const char *p = v.data();
  while (p && *p)
  {
    char c = *p++;
    switch (c)
    {
      case '\\': m_t.append("\\\\"); break;
      case '"':  m_t.append("\\\""); break;
      case '\n': case '\r': case '\t': m_t.append(' '); break;
      default:   m_t.append(c);
    }
  }
  if (!numeric) m_t.append('"');
}

void JsonMLDocVisitor::json_attr(bool &first, const char *key, const DString &value)
{
  if (first) { json_object_start(); first=false; }
  else       { m_t.append(','); }
  json_string(key);
  m_t.append(':');
  json_value(value);
}

bool JsonMLDocVisitor::needsComma()
{
  if (m_lvl < 0) return false;
  if (m_ic & (1ULL<<m_lvl)) return true;
  return false;
}

void JsonMLDocVisitor::beginScope()
{
  m_lvl++;
}

void JsonMLDocVisitor::addComma()
{
  m_ic |= 1ULL << m_lvl;
}

void JsonMLDocVisitor::endScope()
{
  m_lvl--;
}

bool isEmptyQuoted(DString &tmpstr)
{
    DString wows = tmpstr.removeWhiteSpace();
    if (wows == "\"\"" || wows == ",\"\"")
    {
      return true;
    }
    return false;
}

void JsonMLDocVisitor::json_string_start()
{
  if (m_insideString) return;
  m_tmpstr = "";
  if (needsComma()) m_tmpstr.append(',');
  m_tmpstr.append('"');
  m_insideString = true;
}

void JsonMLDocVisitor::json_string_end()
{
  if (!m_insideString) return;

  m_tmpstr.append('"');
  m_insideString = false;
  if (!isEmptyQuoted(m_tmpstr))
  {
    bool comma = m_tmpstr.at(0)==',';
    DString body = m_tmpstr.mid(comma ? 2 : 1, m_tmpstr.length() - (comma ? 3 : 2));
    if (isXsltNumber(body))
    {
      m_tmpstr = comma ? ","+body : body;
    }
    m_t.append(m_tmpstr);
    m_tmpstr = "";
    addComma();
  }
}

void JsonMLDocVisitor::json_string(const char*str)
{
  m_tmpstr = "";
  m_tmpstr.append('"');
  m_tmpstr.append(str);
  m_tmpstr.append('"');
  if (!isEmptyQuoted(m_tmpstr))
  {
    m_t.append(m_tmpstr);
    m_tmpstr = "";
    addComma();
  }
}

void JsonMLDocVisitor::json_object_start()
{
  json_string_end();
  if (needsComma()) m_t.append(',');
  m_t.append('{');
  beginScope();
}

void JsonMLDocVisitor::json_object_end()
{
  json_string_end();
  m_t.append('}');
  endScope();
  addComma();
}

void JsonMLDocVisitor::json_array_start()
{
  json_string_end();
  if (needsComma()) m_t.append(',');
  m_t.append('[');
  beginScope();
}

void JsonMLDocVisitor::json_array_end()
{
  json_string_end();
  m_t.append(']');
  endScope();
  addComma();
}

void JsonMLDocVisitor::operator()(const DocWhiteSpace &w)
{
  json_string_start();
  m_tmpstr.append(' ');
}

////////////////////////////////////////
// visitor functions for leaf nodes
////////////////////////////////////////
void JsonMLDocVisitor::operator()(const DocWord &w )
{
  json_string_start();
  filter(w.word());
}

void JsonMLDocVisitor::operator()(const DocLinkedWord &w)
{
  json_array_start();
  json_string("ref");
  json_object_start();
  json_string("refid");
  m_t.append(':');
  m_t.append('"');
  m_t.append(w.file());
  if (!w.anchor().empty())
  {
    m_t.append("_1");
    m_t.append(w.anchor());
  }
  m_t.append('"');
  m_t.append(',');

  json_string("kindref");
  m_t.append(':');
  if (!w.anchor().empty())
    json_string("member");
  else
    json_string("compound");
  json_object_end();
  json_string_start();
  filter(w.word());
  json_string_end();
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocIndexEntry &ie)
{
  json_array_start();
  json_string("indexentry");

  json_array_start();
  json_string("primaryie");
  m_tmpstr.append(',');
  m_tmpstr.append('"');
  filter(ie.entry());
  m_tmpstr.append('"');
  m_t.append(m_tmpstr);
  json_array_end();

  json_array_start();
  json_string("secondaryie");
  json_array_end();

  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocAnchor &anc)
{
  json_array_start();
  json_string("anchor");
  json_object_start();
  json_string("id");
  m_t.append(':');
  m_t.append('"');
  m_t.append(anc.file());
  m_t.append("_1");
  m_t.append(anc.anchor());
  m_t.append('"');
  json_object_end();
  json_array_end();
}

void JsonMLDocVisitor::startSimpleSect(const DocSimpleSect &s)
{
  json_array_start();
  json_string("simplesect");
  json_object_start();
  json_string("kind");
  m_t.append(':');
  switch(s.type())
  {
    case DocSimpleSect::See:
      json_string("see"); break;
    case DocSimpleSect::Return:
      json_string("return"); break;
    case DocSimpleSect::Author:
      json_string("author"); break;
    case DocSimpleSect::Authors:
      json_string("authors"); break;
    case DocSimpleSect::Version:
      json_string("version"); break;
    case DocSimpleSect::Since:
      json_string("since"); break;
    case DocSimpleSect::Date:
      json_string("date"); break;
    case DocSimpleSect::Note:
      json_string("note"); break;
    case DocSimpleSect::Warning:
      json_string("warning"); break;
    case DocSimpleSect::Pre:
      json_string("pre"); break;
    case DocSimpleSect::Post:
      json_string("post"); break;
    case DocSimpleSect::Copyright:
      json_string("copyright"); break;
    case DocSimpleSect::Invar:
      json_string("invariant"); break;
    case DocSimpleSect::Remark:
      json_string("remark"); break;
    case DocSimpleSect::Attention:
      json_string("attention"); break;
    case DocSimpleSect::Important:
      json_string("important"); break;
    case DocSimpleSect::User:
      json_string("par"); break;
    case DocSimpleSect::Rcs:
      json_string("rcs"); break;
    case DocSimpleSect::Unknown:  break;
  }
  json_object_end();
}

void JsonMLDocVisitor::endSimpleSect(const DocSimpleSect &)
{
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocSimpleSectSep &sep)
{
  const DocSimpleSect *sect = std::get_if<DocSimpleSect>(sep.parent());
  if (sect)
  {
    endSimpleSect(*sect);
    startSimpleSect(*sect);
  }
}

void JsonMLDocVisitor::operator()(const DocRoot &r)
{
  visitChildren(r);
}

void JsonMLDocVisitor::operator()(const DocSimpleSect &s)
{
  startSimpleSect(s);
  if (s.title())
  {
    std::visit(*this,*s.title());
  }
  visitChildren(s);
  endSimpleSect(s);
}


void JsonMLDocVisitor::operator()(const DocPara &p)
{
  json_array_start();
  json_string("para");
  visitChildren(p);
  json_string_end();
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocLink &lnk)
{
  json_array_start();
  json_string("ref");
  json_object_start();
  json_string("refid");
  m_t.append(':');
  m_t.append('"');
  m_t.append(lnk.file());
  if (!lnk.anchor().empty())
  {
    m_t.append("_1");
    m_t.append(lnk.anchor());
  }
  m_t.append('"');
  m_t.append(',');

  json_string("kindref");
  m_t.append(':');
  if (!lnk.anchor().empty())
    json_string("member");
  else
    json_string("compound");
  json_object_end();
  visitChildren(lnk);
  json_string_end();
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocRef &ref)
{
  if (ref.file().empty())
  {
    // unresolved reference: plain text only, as XmlDocVisitor (no ref element)
    if (!ref.hasLinkText())
    {
      json_string_start();
      filter(ref.targetTitle());
    }
    visitChildren(ref);
    return;
  }
  const DString anchor = ref.isSubPage() ? DString() : ref.anchor();
  json_array_start();
  json_string("ref");
  json_object_start();
  json_string("refid");
  m_t.append(':');
  m_t.append('"');
  m_t.append(ref.file());
  if (!anchor.empty())
  {
    m_t.append("_1");
    m_t.append(anchor);
  }
  m_t.append('"');
  m_t.append(',');

  json_string("kindref");
  m_t.append(':');
  if (!anchor.empty())
    json_string("member");
  else
    json_string("compound");
  json_object_end();
  // if no inline link text then use the resolved target title
  if (!ref.hasLinkText())
  {
    json_string_start();
    filter(ref.targetTitle());
  }
  visitChildren(ref);
  json_string_end();
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocInternalRef &ref)
{
  json_array_start();
  json_string("ref");
  json_object_start();
  json_string("refid");
  m_t.append(':');
  m_t.append('"');
  m_t.append(ref.file());
  if (!ref.anchor().empty())
  {
    m_t.append("_1");
    m_t.append(ref.anchor());
  }
  m_t.append('"');
  m_t.append(',');
  json_string("kindref");
  m_t.append(':');
  if (!ref.anchor().empty())
    json_string("member");
  else
    json_string("compound");
  json_object_end();
  visitChildren(ref);
  json_array_end();
  // trailing space after the ref
  json_string_start();
  m_tmpstr.append(' ');
}

void JsonMLDocVisitor::operator()(const DocTitle &t)
{
  json_array_start();
  json_string("title");
  visitChildren(t);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocAutoList &l)
{
  json_array_start();
  if (l.isEnumList())
  {
    json_string("orderedlist");
  }
  else
  {
    json_string("itemizedlist");
  }
  visitChildren(l);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocAutoListItem &li)
{
  json_array_start();
  json_string("listitem");
  // task-list markers
  switch (li.itemNumber())
  {
    case DocAutoList::Unchecked:
      json_object_start(); json_string("override"); m_t.append(':'); json_value("unchecked"); json_object_end();
      break;
    case DocAutoList::Checked_x:
    case DocAutoList::Checked_X:
      json_object_start(); json_string("override"); m_t.append(':'); json_value("checked"); json_object_end();
      break;
    default:
      break;
  }
  visitChildren(li);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocSimpleList &li)
{
  json_array_start();
  json_string("itemizedlist");
  visitChildren(li);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocSimpleListItem &li)
{
  json_array_start();
  json_string("listitem");
  if (li.paragraph())
  {
    std::visit(*this,*li.paragraph());
  }
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocStyleChange &s)
{
  switch (s.style())
  {
    case DocStyleChange::Bold:
      if (s.enable()) {json_array_start(); json_string("bold");} else json_array_end();
      break;
    case DocStyleChange::S:
      if (s.enable()) {json_array_start(); json_string("s");} else json_array_end();
      break;
    case DocStyleChange::Strike:
      if (s.enable()) {json_array_start(); json_string("strike");} else json_array_end();
      break;
    case DocStyleChange::Del:
      if (s.enable()) {json_array_start(); json_string("del");} else json_array_end();
      break;
    case DocStyleChange::Underline:
      if (s.enable()) {json_array_start(); json_string("underline");} else json_array_end();
      break;
    case DocStyleChange::Ins:
      if (s.enable()) {json_array_start(); json_string("ins");} else json_array_end();
      break;
    case DocStyleChange::Italic:
      if (s.enable()) {json_array_start(); json_string("emphasis");} else json_array_end();
      break;
    case DocStyleChange::Kbd:
    case DocStyleChange::Typewriter:
    case DocStyleChange::Code:
      if (s.enable()) {json_array_start(); json_string("computeroutput");} else json_array_end();
      break;
    case DocStyleChange::Subscript:
      if (s.enable()) {json_array_start(); json_string("subscript");} else json_array_end();
      break;
    case DocStyleChange::Superscript:
      if (s.enable()) {json_array_start(); json_string("superscript");} else json_array_end();
      break;
    case DocStyleChange::Center:
      if (s.enable()) {json_array_start(); json_string("center");} else json_array_end();
      break;
    case DocStyleChange::Small:
      if (s.enable()) {json_array_start(); json_string("small");} else json_array_end();
      break;
    case DocStyleChange::Cite:
      if (s.enable()) {json_array_start(); json_string("cite");} else json_array_end();
      break;
    case DocStyleChange::Preformatted:
      if (s.enable())
      {
        json_array_start();
        json_string("preformatted");
      }
      else
      {
        json_array_end();
      }
      break;
    case DocStyleChange::Div:  /* HTML only */ break;
    case DocStyleChange::Span: /* HTML only */ break;
  }
}

void JsonMLDocVisitor::filter(const DString &str)
{
  if (str.empty())
    return;
  const char *p=str.data();
  char c;
  while (*p)
  {
    c=*p++;
    switch(c)
    {
      case '\n':  m_tmpstr.append(' ');      break;
      case '\\':  m_tmpstr.append("\\\\");   break;
      case '"':   m_tmpstr.append("\\\"");   break;
      default:    m_tmpstr.append(c);
    }
  }
}

static DString xmlEntityToLiteral(const DString &xmlRep)
{
  DString out = substitute(xmlRep,   "&amp;",  "&");
  out          = substitute(out,      "&lt;",   "<");
  out          = substitute(out,      "&gt;",   ">");
  out          = substitute(out,      "&quot;", "\"");
  out          = substitute(out,      "&apos;", "'");
  return out;
}

void JsonMLDocVisitor::operator()(const DocSymbol &sy)
{
  const char *res = HtmlEntityMapper::instance().xml(sy.symbol());
  if (res)
  {
    DString xmlRep = res;
    if (xmlRep.length()>2 && xmlRep.at(0)=='<' && xmlRep.endsWith("/>"))
    {
      DString name = xmlRep.mid(1,xmlRep.length()-3);
      json_array_start();
      json_string(name.data());
      json_array_end();
    }
    else
    {
      json_string_start();
      filter(xmlEntityToLiteral(xmlRep));
    }
  }
  else
  {
    err("JSON: non supported HTML-entity found: {}\n",
        HtmlEntityMapper::instance().html(sy.symbol(),true));
  }
}

void JsonMLDocVisitor::operator()(const DocEmoji &sy)
{
  const char *res = EmojiEntityMapper::instance().name(sy.index());
  if (res)
  {
    DString name=res;
    name = name.mid(1,name.length()-2);
    json_array_start();
    json_string("emoji");
    json_object_start();
    json_string("name");
    m_t.append(':');

    bool numeric = !name.empty();
    for (uint32_t i=0; i<name.length() && numeric; i++)
    {
      char c = name.at(i);
      if (!(isdigit(c) || (i==0 && c=='-'))) numeric=false;
    }
    if (name.length()==1 && name.at(0)=='-') numeric=false;
    if (numeric)
    {
      m_t.append(name);
    }
    else
    {
      m_t.append('"');
      m_t.append(name);
      m_t.append('"');
    }
    m_t.append(',');
    json_string("unicode");
    m_t.append(':');
    m_t.append('"');
    m_t.append(EmojiEntityMapper::instance().unicode(sy.index()));
    m_t.append('"');
    json_object_end();
    json_array_end();
  }
  else
  {
    json_string_start();
    filter(sy.name());
  }
}

void JsonMLDocVisitor::operator()(const DocURL &u)
{
  json_array_start();
  json_string("ulink");
  json_object_start();
  json_string("url");
  m_t.append(':');

  json_value(u.isEmail() ? "mailto:"+u.url() : u.url());
  json_object_end();
  json_string_start();
  filter(u.url());
  json_string_end();
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocLineBreak &)
{
  json_array_start();
  json_string("linebreak");
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocHorRuler &)
{
  json_array_start();
  json_string("hruler");
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocVerbatim &s)
{
  switch(s.type())
  {
    case DocVerbatim::JavaDocLiteral:
      json_array_start();
      json_string("javadocliteral");
      json_string_start();
      filter(s.text());
      json_string_end();
      json_array_end();
      break;
    case DocVerbatim::JavaDocCode:
      json_array_start();
      json_string("javadoccode");
      json_string_start();
      filter(s.text());
      json_string_end();
      json_array_end();
      break;
    case DocVerbatim::Verbatim:
      json_array_start();
      json_string("verbatim");
      json_string_start();
      filter(s.text());
      json_string_end();
      json_array_end();
      break;
    case DocVerbatim::HtmlOnly:
      json_array_start();
      json_string("htmlonly");
      if (s.isBlock())
      {
        json_object_start();
        json_string("block");
        m_t.append(':');
        m_t.append('"');
        m_t.append("yes");
        m_t.append('"');
        json_object_end();
      }
      json_string_start();
      filter(s.text());
      json_string_end();
      json_array_end();
      break;
    case DocVerbatim::RtfOnly:
      json_array_start();
      json_string("rtfonly");
      json_string_start();
      filter(s.text());
      json_string_end();
      json_array_end();
      break;
    case DocVerbatim::ManOnly:
      json_array_start();
      json_string("manonly");
      json_string_start();
      filter(s.text());
      json_string_end();
      json_array_end();
      break;
    case DocVerbatim::LatexOnly:
      json_array_start();
      json_string("latexonly");
      json_string_start();
      filter(s.text());
      json_string_end();
      json_array_end();
      break;
    case DocVerbatim::DocbookOnly:
      json_array_start();
      json_string("docbookonly");
      json_string_start();
      filter(s.text());
      json_string_end();
      json_array_end();
      break;
    case DocVerbatim::Dot:
      json_array_start();
      json_string("dot");
      json_string_start();
      filter(s.text());
      json_string_end();
      json_array_end();
      break;
    case DocVerbatim::Msc:
      json_array_start();
      json_string("msc");
      json_string_start();
      filter(s.text());
      json_string_end();
      json_array_end();
      break;
    case DocVerbatim::PlantUML:
      json_array_start();
      json_string("plantuml");
      json_string_start();
      filter(s.text());
      json_string_end();
      json_array_end();
      break;
    case DocVerbatim::Mermaid:
      json_array_start();
      json_string("mermaid");
      json_string_start();
      filter(s.text());
      json_string_end();
      json_array_end();
      break;
    case DocVerbatim::XmlOnly:
      // XML-only blocks are emitted as raw text
      json_string_start();
      filter(s.text());
      break;
    case DocVerbatim::Code:
      {
        DString lang = m_langExt;
        if (!s.language().empty()) lang = s.language();
        SrcLangExt langExt = getLanguageFromCodeLang(lang);
        json_array_start();
        json_string("programlisting");
        if (!s.language().empty())
        {
          bool first=true;
          json_attr(first,"filename",lang);
          json_object_end();
        }
        getCodeParser(lang).parseCode(*m_ci,s.context(),s.text(),langExt,
                                      Config_getBool(STRIP_CODE_COMMENTS),
                                      CodeParserOptions().setExample(s.isExample(),s.exampleFile()));
        json_array_end();
      }
      break;
  }
}

void JsonMLDocVisitor::operator()(const DocInclude &inc)
{
  SrcLangExt langExt = getLanguageFromFileName(inc.extension());
  auto startListing = [&]()
  {
    json_array_start();
    json_string("programlisting");
    bool first=true;
    json_attr(first,"filename",inc.file());
    json_object_end();
  };
  switch(inc.type())
  {
    case DocInclude::HtmlInclude:
      json_array_start();
      json_string("htmlonly");
      if (inc.isBlock())
      {
        json_object_start();
        json_string("block");
        m_t.append(':');
        m_t.append('"');
        m_t.append("yes");
        m_t.append('"');
        json_object_end();
      }
      json_string_start();
      filter(inc.text());
      json_string_end();
      json_array_end();
      break;
    case DocInclude::LatexInclude:
      json_array_start();
      json_string("latexonly");
      json_string_start();
      filter(inc.text());
      json_string_end();
      json_array_end();
      break;
    case DocInclude::RtfInclude:
      json_array_start();
      json_string("rtfonly");
      json_string_start();
      filter(inc.text());
      json_string_end();
      json_array_end();
      break;
    case DocInclude::ManInclude:
      json_array_start();
      json_string("manonly");
      json_string_start();
      filter(inc.text());
      json_string_end();
      json_array_end();
      break;
    case DocInclude::DocbookInclude:
      json_array_start();
      json_string("docbookonly");
      json_string_start();
      filter(inc.text());
      json_string_end();
      json_array_end();
      break;
    case DocInclude::VerbInclude:
      json_array_start();
      json_string("verbatim");
      json_string_start();
      filter(inc.text());
      json_string_end();
      json_array_end();
      break;
    case DocInclude::XmlInclude:
      json_string_start();
      filter(inc.text());
      break;
    case DocInclude::IncWithLines:
      {
        startListing();
        FileInfo cfi( inc.file().str() );
        auto fd = createFileDef( cfi.dirPath(), cfi.fileName());
        // same options as XmlDocVisitor
        getCodeParser(inc.extension()).parseCode(*m_ci,inc.context(),
                                          inc.text(),
                                          langExt,
                                          inc.stripCodeComments(),
                                          CodeParserOptions()
                                          .setExample(inc.isExample(),inc.exampleFile())
                                          .setFileDef(fd.get())
                                          .setInlineFragment(true)
                                         );
        json_array_end();
      }
      break;
    case DocInclude::Include:
      startListing();
      getCodeParser(inc.extension()).parseCode(*m_ci,inc.context(),
                                        inc.text(),
                                        langExt,
                                        inc.stripCodeComments(),
                                        CodeParserOptions()
                                        .setExample(inc.isExample(),inc.exampleFile())
                                        .setInlineFragment(true)
                                        .setShowLineNumbers(false)
                                       );
      json_array_end();
      break;
    case DocInclude::DontInclude:
    case DocInclude::DontIncWithLines:
      // the listing is produced by the following DocIncOperator nodes
      break;
    case DocInclude::Snippet:
    case DocInclude::SnippetWithLines:
      startListing();
      // trimLeft is now a flag on DocInclude, not a separate type
      CodeFragmentManager::instance().parseCodeFragment(*m_ci,
                                       inc.file(),
                                       inc.blockId(),
                                       inc.context(),
                                       inc.type()==DocInclude::SnippetWithLines,
                                       inc.trimLeft(),
                                       inc.stripCodeComments()
                                      );
      json_array_end();
      break;
  }
}

void JsonMLDocVisitor::operator()(const DocIncOperator &op)
{
  // \line \skip \until ... :
  // one listing spanning all operators of a \dontinclude,
  // everything else in between is hidden
  if (op.isFirst())
  {
    if (!m_hide)
    {
      json_array_start();
      json_string("programlisting");
      bool first=true;
      json_attr(first,"filename",op.includeFileName());
      json_object_end();
    }
    pushHidden(m_hide);
    m_hide = true;
  }
  DString locLangExt = getFileNameExtension(op.includeFileName());
  if (locLangExt.empty()) locLangExt = m_langExt;
  SrcLangExt langExt = getLanguageFromFileName(locLangExt);
  if (op.type()!=DocIncOperator::Skip)
  {
    m_hide = popHidden();
    if (!m_hide)
    {
      std::unique_ptr<FileDef> fd;
      if (!op.includeFileName().empty())
      {
        FileInfo cfi( op.includeFileName().str() );
        fd = createFileDef( cfi.dirPath(), cfi.fileName() );
      }
      getCodeParser(locLangExt).parseCode(*m_ci,op.context(),
                                          op.text(),langExt,
                                          op.stripCodeComments(),
                                          CodeParserOptions()
                                          .setExample(op.isExample(),op.exampleFile())
                                          .setFileDef(fd.get())
                                          .setStartLine(op.line())
                                          .setShowLineNumbers(op.showLineNo())
                                         );
    }
    pushHidden(m_hide);
    m_hide = true;
  }
  if (op.isLast())
  {
    m_hide = popHidden();
    if (!m_hide) json_array_end();
  }
}

void JsonMLDocVisitor::operator()(const DocHtmlDescList &dl)
{
  json_array_start();
  json_string("variablelist");
  visitChildren(dl);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocHtmlDescTitle &dt)
{
  json_array_start();
  json_string("varlistentry");
  json_array_start();
  json_string("term");
  visitChildren(dt);
  json_array_end();
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocHtmlDescData &dd)
{
  json_array_start();
  json_string("listitem");
  visitChildren(dd);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocParamSect &s)
{
  json_array_start();
  json_string("parameterlist");
  json_object_start();
  json_string("kind");
  m_t.append(':');
  m_t.append('"');
  switch(s.type())
  {
    case DocParamSect::Param:
      m_t.append("param"); break;
    case DocParamSect::RetVal:
      m_t.append("retval"); break;
    case DocParamSect::Exception:
      m_t.append("exception"); break;
    case DocParamSect::TemplateParam:
      m_t.append("templateparam"); break;
    default:
      ASSERT(0);
  }
  m_t.append('"');
  json_object_end();
  visitChildren(s);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocParamList &pl)
{
  json_array_start();
  json_string("parameteritem");
  json_array_start();
  json_string("parameternamelist");

  for (const auto &param : pl.parameters())
  {
    // optional [parametertype,...]
    if (!pl.paramTypes().empty())
    {
      json_array_start();
      json_string("parametertype");
      for (const auto &type : pl.paramTypes())
      {
        std::visit(*this,type);
      }
      json_string_end();
      json_array_end();
    }

    json_array_start();
    json_string("parametername");
    if (pl.direction()!=DocParamSect::Unspecified)
    {
      json_object_start();
      json_string("direction");
      m_t.append(':');
      if (pl.direction()==DocParamSect::In)         json_value("in");
      else if (pl.direction()==DocParamSect::Out)   json_value("out");
      else if (pl.direction()==DocParamSect::InOut) json_value("inout");
      json_object_end();
    }
    std::visit(*this,param);
    json_string_end();
    json_array_end();
  }
  json_array_end();

  json_array_start();
  json_string("parameterdescription");
  for (const auto &par : pl.paragraphs())
  {
    std::visit(*this,par);
  }
  json_array_end();
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocParBlock &pb)
{
  json_array_start();
  json_string("parblock");
  visitChildren(pb);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocXRefItem &x)
{
  if (x.title().empty()) return;
  json_array_start();
  json_string("xrefsect");
  json_object_start();
  json_string("id");
  m_t.append(':');
  m_t.append('"');
  m_t.append(x.file());
  m_t.append("_1");
  m_t.append(x.anchor());
  m_t.append('"');
  json_object_end();

  json_array_start();
  json_string("xreftitle");
  json_string_start();
  filter(x.title());
  json_string_end();
  json_array_end();

  json_array_start();
  json_string("xrefdescription");
  visitChildren(x);
  json_array_end();

  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocCite &cite)
{
  auto opt = cite.option();
  if (!cite.file().empty() && opt.noCite())
  {
    // no link wanted, plain cite text (as XmlDocVisitor)
    json_string_start();
    filter(cite.getText());
  }
  else if (!cite.file().empty())
  {
    json_array_start();
    json_string("ref");
    json_object_start();
    json_string("refid");
    m_t.append(':');
    m_t.append('"');
    m_t.append(cite.file());
    if (!cite.anchor().empty())
    {
      m_t.append("_1");
      m_t.append(cite.anchor());
    }
  m_t.append('"');
  m_t.append(',');
  json_string("kindref");
  m_t.append(':');
  json_string(cite.anchor().empty() ? "compound" : "member");
  json_object_end();
  json_string_start();
  filter(cite.getText());
    json_string_end();
    json_array_end();
  }
  else
  {
    // unresolved cite: bold [target], same as XmlDocVisitor
    json_array_start();
    json_string("bold");
    json_string_start();
    if (!opt.noPar()) filter("[");
    filter(cite.target());
    if (!opt.noPar()) filter("]");
    json_string_end();
    json_array_end();
  }
}

void JsonMLDocVisitor::operator()(const DocSeparator &)
{
  json_array_end();
  json_array_start();
  json_string("parametertype");
}

void JsonMLDocVisitor::operator()(const DocFormula &f)
{
  json_array_start();
  json_string("formula");
  bool first=true;
  json_attr(first,"id",DString().setNum(f.id()));
  if (!first) json_object_end();
  json_string_start();
  filter(substitute(f.text(),"\n",""));
  json_string_end();
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocSection &s)
{
  int orgSectionLevel = m_sectionLevel;
  DString sectId = s.file();
  if (!s.anchor().empty()) sectId += "_1"+s.anchor();
  while (m_sectionLevel+1<s.level())
  {
    m_sectionLevel++;
    json_array_start();
    json_string(("sect"+DString().setNum(m_sectionLevel)).data());
    bool first=true;
    json_attr(first,"id",sectId+"_1s"+DString().setNum(m_sectionLevel));
    if (!first) json_object_end();
  }
  m_sectionLevel++;
  json_array_start();
  json_string(("sect"+DString().setNum(s.level())).data());
  bool first=true;
  json_attr(first,"id",sectId);
  if (!first) json_object_end();
  if (s.title())
  {
    std::visit(*this,*s.title());
  }
  visitChildren(s);
  json_array_end();
  m_sectionLevel--;
  while (orgSectionLevel<m_sectionLevel)
  {
    json_array_end();
    m_sectionLevel--;
  }
}

void JsonMLDocVisitor::operator()(const DocHtmlList &s)
{
  json_array_start();
  if (s.type()==DocHtmlList::Ordered)
  {
    json_string("orderedlist");
    bool first=true;
    for (const auto &opt : s.attribs())
    {
      json_attr(first,opt.name.data(),opt.value);
    }
    if (!first) json_object_end();
  }
  else
  {
    json_string("itemizedlist");
  }
  visitChildren(s);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocHtmlListItem &l)
{
  json_array_start();
  json_string("listitem");
  bool first=true;
  for (const auto &opt : l.attribs())
  {
    if (opt.name=="value") json_attr(first,"value",opt.value);
  }
  if (!first) json_object_end();
  visitChildren(l);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocHtmlTable &t)
{
  json_array_start();
  json_string("table");
  bool first=true;
  json_attr(first,"rows",DString().setNum(static_cast<uint64_t>(t.numRows())));
  json_attr(first,"cols",DString().setNum(static_cast<uint64_t>(t.numColumns())));
  for (const auto &opt : t.attribs())
  {
    if (opt.name=="width") json_attr(first,"width",opt.value);
  }
  json_object_end();
  if (t.caption())
  {
    std::visit(*this,*t.caption());
  }
  visitChildren(t);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocHtmlRow &r)
{
  json_array_start();
  json_string("row");
  visitChildren(r);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocHtmlCell &c)
{
  json_array_start();
  json_string("entry");
  bool first=true;
  json_attr(first,"thead",c.isHeading() ? "yes" : "no");
  for (const auto &opt : c.attribs())
  {
    if (opt.name=="colspan" || opt.name=="rowspan")
    {
      json_attr(first,opt.name.data(),DString().setNum(opt.value.toInt()));
    }
    else if (opt.name=="align" &&
             (opt.value=="right" || opt.value=="left" || opt.value=="center"))
    {
      json_attr(first,"align",opt.value);
    }
    else if (opt.name=="valign" &&
             (opt.value=="bottom" || opt.value=="top" || opt.value=="middle"))
    {
      json_attr(first,"valign",opt.value);
    }
    else if (opt.name=="width")
    {
      json_attr(first,"width",opt.value);
    }
    else if (opt.name=="class")
    {
      if (opt.value.startsWith("markdownTable"))
      {
        if      (opt.value.endsWith("Right"))  json_attr(first,"align","right");
        else if (opt.value.endsWith("Left"))   json_attr(first,"align","left");
        else if (opt.value.endsWith("Center")) json_attr(first,"align","center");
      }
      else if (!opt.value.empty())
      {
        json_attr(first,"class",opt.value);
      }
    }
  }
  json_object_end();
  visitChildren(c);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocHtmlCaption &c)
{
  json_array_start();
  json_string("caption");
  bool first=true;
  if (!c.file().empty())
  {
    json_attr(first,"id",stripPath(c.file())+"_1"+c.anchor());
  }
  if (!first) json_object_end();
  visitChildren(c);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocInternal &i)
{
  json_array_start();
  json_string("internal");
  visitChildren(i);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocHRef &href)
{
  json_array_start();
  json_string("ulink");
  bool first=true;
  json_attr(first,"url",xmlEntityToLiteral(href.url()));
  json_object_end();
  visitChildren(href);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocHtmlSummary &s)
{
  json_array_start();
  json_string("summary");
  visitChildren(s);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocHtmlDetails &d)
{
  json_array_start();
  json_string("details");
  auto summary = d.summary();
  if (summary)
  {
    std::visit(*this,*summary);
  }
  visitChildren(d);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocHtmlHeader &header)
{
  json_array_start();
  json_string("heading");
  bool first=true;
  json_attr(first,"level",DString().setNum(header.level()));
  json_object_end();
  visitChildren(header);
  json_array_end();
}

void JsonMLDocVisitor::visitPreStart(const char *cmd, const DString &name, bool writeType,
                       DocImage::Type type, const DString &width, const DString &height,
                       const DString &engine, const DString &alt, bool inlineImage)
{
  json_array_start();
  json_string(cmd);
  bool first=true;
  if (writeType)
  {
    const char *t="html";
    switch(type)
    {
      case DocImage::Html:    t="html";    break;
      case DocImage::Latex:   t="latex";   break;
      case DocImage::Rtf:     t="rtf";     break;
      case DocImage::DocBook: t="docbook"; break;
      case DocImage::Xml:     t="xml";     break;
    }
    json_attr(first,"type",t);
  }
  if (!name.empty())   json_attr(first,"name",name);
  if (!width.empty())  json_attr(first,"width",width);
  if (!height.empty()) json_attr(first,"height",height);
  if (!engine.empty()) json_attr(first,"engine",engine);
  if (!alt.empty())    json_attr(first,"alt",alt);
  if (inlineImage)       json_attr(first,"inline","yes");
  if (!first) json_object_end();
}

void JsonMLDocVisitor::operator()(const DocImage &img)
{
  DString url = img.url();
  DString baseName = url.empty() ? img.relPath()+img.name() : correctURL(url,img.relPath());
  DString altValue;
  for (const auto &att : img.attribs())
  {
    if (att.name=="alt") { altValue=att.value; break; }
  }
  // url may carry XML entities (e.g. &amp;)
  visitPreStart("image", xmlEntityToLiteral(baseName), true, img.type(), img.width(), img.height(),
                DString(), altValue, img.isInlineImage());
  visitChildren(img);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocDotFile &df)
{
  visitPreStart("dotfile", stripPath(df.file()), false, DocImage::Html, df.width(), df.height());
  visitChildren(df);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocMscFile &df)
{
  visitPreStart("mscfile", stripPath(df.file()), false, DocImage::Html, df.width(), df.height());
  visitChildren(df);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocDiaFile &df)
{
  visitPreStart("diafile", stripPath(df.file()), false, DocImage::Html, df.width(), df.height());
  visitChildren(df);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocPlantUmlFile &df)
{
  visitPreStart("plantumlfile", stripPath(df.file()), false, DocImage::Html, df.width(), df.height());
  visitChildren(df);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocMermaidFile &df)
{
  visitPreStart("mermaidfile", stripPath(df.file()), false, DocImage::Html, df.width(), df.height());
  visitChildren(df);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocSecRefItem &ref)
{
  json_array_start();
  json_string("tocitem");
  bool first=true;
  DString id = ref.file();
  if (!ref.anchor().empty()) id += "_1"+ref.anchor();
  json_attr(first,"id",id);
  json_object_end();
  visitChildren(ref);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocSecRefList &l)
{
  json_array_start();
  json_string("toclist");
  visitChildren(l);
  json_array_end();
}

void JsonMLDocVisitor::operator()(const DocText &t)
{
  visitChildren(t);
}

void JsonMLDocVisitor::operator()(const DocHtmlBlockQuote &q)
{
  json_array_start();
  json_string("blockquote");
  visitChildren(q);
  json_array_end();
}
