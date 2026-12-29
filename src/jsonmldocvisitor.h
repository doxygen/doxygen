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

#ifndef JSONMLDOCVISITOR_H
#define JSONMLDOCVISITOR_H

#include <memory>

#include "dstring.h"
#include "docvisitor.h"
#include "docnode.h"
#include "textstream.h"

class OutputCodeList;
class DString;
class JsonMLCodeGenerator;

/*! @brief Visitor implementation for JsonML output. */
class JsonMLDocVisitor : public DocVisitor
{
    friend class JsonMLCodeGenerator;
  public:
    JsonMLDocVisitor(DString &t, const DString &langExt = DString());
    ~JsonMLDocVisitor() override;

    /*! Write ["programlisting",...] for C++ code, as the concept codepart in xmlgen. */
    void writeCodeListing(const DString &scopeName, const DString &code);

    //--------------------------------------
    // visitor functions for leaf nodes
    //--------------------------------------

    void operator()(const DocWord &);
    void operator()(const DocLinkedWord &);
    void operator()(const DocWhiteSpace &);
    void operator()(const DocSymbol &);
    void operator()(const DocEmoji &);
    void operator()(const DocURL &);
    void operator()(const DocLineBreak &);
    void operator()(const DocHorRuler &);
    void operator()(const DocStyleChange &);
    void operator()(const DocVerbatim &);
    void operator()(const DocAnchor &);
    void operator()(const DocInclude &);
    void operator()(const DocIncOperator &);
    void operator()(const DocFormula &);
    void operator()(const DocIndexEntry &);
    void operator()(const DocSimpleSectSep &);
    void operator()(const DocCite &);
    void operator()(const DocSeparator &);

    //--------------------------------------
    // visitor functions for compound nodes
    //--------------------------------------

    void operator()(const DocAutoList &);
    void operator()(const DocAutoListItem &);
    void operator()(const DocPara &);
    void operator()(const DocRoot &);
    void operator()(const DocSimpleSect &);
    void operator()(const DocTitle &);
    void operator()(const DocSimpleList &);
    void operator()(const DocSimpleListItem &);
    void operator()(const DocSection &);
    void operator()(const DocHtmlList &);
    void operator()(const DocHtmlListItem &);
    void operator()(const DocHtmlDescList &);
    void operator()(const DocHtmlDescTitle &);
    void operator()(const DocHtmlDescData &);
    void operator()(const DocHtmlTable &);
    void operator()(const DocHtmlRow &);
    void operator()(const DocHtmlCell &);
    void operator()(const DocHtmlCaption &);
    void operator()(const DocInternal &);
    void operator()(const DocHRef &);
    void operator()(const DocHtmlSummary &);
    void operator()(const DocHtmlDetails &);
    void operator()(const DocHtmlHeader &);
    void operator()(const DocImage &);
    void operator()(const DocDotFile &);
    void operator()(const DocMscFile &);
    void operator()(const DocDiaFile &);
    void operator()(const DocPlantUmlFile &);
    void operator()(const DocMermaidFile &);
    void operator()(const DocLink &);
    void operator()(const DocRef &);
    void operator()(const DocSecRefItem &);
    void operator()(const DocSecRefList &);
    void operator()(const DocParamSect &);
    void operator()(const DocParamList &);
    void operator()(const DocXRefItem &);
    void operator()(const DocInternalRef &);
    void operator()(const DocText &);
    void operator()(const DocHtmlBlockQuote &);
    void operator()(const DocVhdlFlow &) {}
    void operator()(const DocParBlock &);

  private:
    template<class T>
    void visitChildren(const T &t)
    {
      for (const auto &child : t.children())
      {
        if (m_hide && !std::holds_alternative<DocIncOperator>(child)) continue;
        std::visit(*this, child);
      }
    }

    //--------------------------------------
    // helper functions
    //--------------------------------------
    void startSimpleSect(const DocSimpleSect &s);
    void endSimpleSect(const DocSimpleSect &s);
    bool needsComma();
    void beginScope();
    void addComma();
    void endScope();
    void json_string_start();
    void json_string_end();
    void json_string(const char*str);
    void json_object_start();
    void json_object_end();
    void json_array_start();
    void json_array_end();
    void json_value(const DString &v);
    void json_attr(bool &first, const char *key, const DString &value);
    void visitPreStart(const char *cmd, const DString &name, bool writeType,
                       DocImage::Type type, const DString &width, const DString &height,
                       const DString &engine = DString(), const DString &alt = DString(),
                       bool inlineImage = false);
    //--------------------------------------
    // state variables
    //--------------------------------------
    bool m_insideString;
    bool m_hide;
    int m_lvl;
    int m_sectionLevel;
    uint64_t m_ic;
    DString &m_t;
    DString m_tmpstr;
    DString m_langExt;                  // default code language
    std::unique_ptr<OutputCodeList> m_ci; // holds the JsonMLCodeGenerator
    void filter(const DString &str);
};

#endif
