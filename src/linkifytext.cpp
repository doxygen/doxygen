/*****************************************************************************
 *
 * Copyright (C) 1997-2026 by Dimitri van Heesch.
 *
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

// own header
#include "linkifytext.h"

#include <algorithm>
#include <string>

// other includes
#include "classdef.h"
#include "conceptdef.h"
#include "filedef.h"
#include "memberdef.h"
#include "regex.h"
#include "symbolresolver.h"
#include "trace.h"
#include "util.h"

// Returns the name of the template parameter declared by \a a, or an empty string if it cannot be determined.
static std::string templateParameterName(const Argument &a,SrcLangExt lang)
{
  bool fromType = a.name.empty(); // type parameters like "typename T" have their name in the type
  std::string_view s = fromType ? a.type.view() : a.name.view();
  auto isSpaceOrDot = [](char c) { return c==' ' || c=='\t' || c=='\n' || c=='.'; };
  while (!s.empty() && isSpaceOrDot(s.back())) s.remove_suffix(1); // also strips parameter pack ellipsis
  size_t end = s.length();
  size_t start = end;
  while (start>0 && isId(s[start-1])) start--;
  if (start==end) return std::string();
  if (fromType)
  {
    std::string_view prefix = s.substr(0,start);
    while (!prefix.empty() && isSpaceOrDot(prefix.back())) prefix.remove_suffix(1);
    auto endsWithKeyword = [&prefix](std::string_view kw)
    {
      return prefix.length()>=kw.length() &&
             prefix.substr(prefix.length()-kw.length())==kw &&
             (prefix.length()==kw.length() || !isId(prefix[prefix.length()-kw.length()-1]));
    };
    bool hasKeyword = endsWithKeyword("class") || endsWithKeyword("typename") || endsWithKeyword("struct") || endsWithKeyword("record");
    // in C# and Java the type parameter is just an identifier
    if (!hasKeyword && !(prefix.empty() && lang!=SrcLangExt::Cpp)) return std::string();
  }
  return std::string(s.substr(start));
}

static void addTemplateParameterNames(const ArgumentList &al,SrcLangExt lang,std::vector<std::string> &names)
{
  for (const Argument &a : al)
  {
    std::string name = templateParameterName(a,lang);
    if (!name.empty()) names.push_back(std::move(name));
  }
}

// Collects the names of the template parameters that are in effect for the
// definitions in \a options. These names hide any symbol with the same name.
static std::vector<std::string> getTemplateParameterNames(const LinkifyTextOptions &options)
{
  std::vector<std::string> names;
  for (const ArgumentList *al : options.templateArgumentLists())
  {
    if (al) addTemplateParameterNames(*al,options.scope() ? options.scope()->getLanguage() : SrcLangExt::Cpp,names);
  }
  auto addScopes = [&names](const Definition *d)
  {
    for (; d; d=d->getOuterScope())
    {
      SrcLangExt lang = d->getLanguage();
      if (d->definitionType()==Definition::TypeClass)
      {
        const ClassDef *cd = toClassDef(d);
        if (cd->templateMaster()==nullptr) // template instances have their arguments substituted
        {
          addTemplateParameterNames(cd->templateArguments(),lang,names);
        }
      }
      else if (d->definitionType()==Definition::TypeMember)
      {
        const MemberDef *md = toMemberDef(d);
        addTemplateParameterNames(md->templateArguments(),lang,names);
        for (const ArgumentList &al : md->definitionTemplateParameterLists())
        {
          addTemplateParameterNames(al,lang,names);
        }
      }
      else if (d->definitionType()==Definition::TypeConcept)
      {
        addTemplateParameterNames(toConceptDef(d)->getTemplateParameterList(),lang,names);
      }
      else
      {
        break;
      }
    }
  };
  addScopes(options.self());
  if (options.scope()!=options.self()) addScopes(options.scope());
  return names;
}

void linkifyText(const TextGeneratorIntf &out, const DString &text,
    const LinkifyTextOptions &options)
{
  const Definition *scope = options.scope();
  const FileDef *fileScope = options.fileScope();
  const Definition *self = options.self();
  AUTO_TRACE("scope={} fileScope={} text={} autoBreak={} external={} keepSpaces={} indentLevel={}",
      scope?scope->name():"",fileScope?fileScope->name():"",
      text,options.autoBreak(),options.external(),options.keepSpaces(),options.indentLevel());
  if (text.empty()) return;

  //printf("linkify='%s'\n",qPrint(text));
  std::string_view txtStr=text.view();
  size_t strLen = txtStr.length();
  if (strLen==0) return;

  static const reg::Ex regExp(R"((::)?\a[\w~!\\.:$"]*)");
  reg::Iterator it(txtStr,regExp);
  reg::Iterator end;

  //printf("linkifyText scope=%s fileScope=%s strtxt=%s strlen=%zu external=%d\n",
  //    scope ? qPrint(scope->name()):"<none>",
  //    fileScope ? qPrint(fileScope->name()) : "<none>",
  //    qPrint(txtStr),strLen,options.external());
  const std::vector<std::string> templateNames = getTemplateParameterNames(options);
  size_t index=0;
  size_t skipIndex=0;
  size_t floatingIndex=0;
  for (; it!=end ; ++it) // for each word from the text string
  {
    const auto &match = *it;
    size_t newIndex = match.position();
    size_t matchLen = match.length();
    floatingIndex+=newIndex-skipIndex+matchLen;
    if (newIndex>0 && txtStr.at(newIndex-1)=='0') // ignore hex numbers (match x00 in 0x00)
    {
      std::string_view part = txtStr.substr(skipIndex,newIndex+matchLen-skipIndex);
      out.writeString(part,options.keepSpaces());
      skipIndex=index=newIndex+matchLen;
      continue;
    }

    // add non-word part to the result
    bool insideString=false;
    for (size_t i=index;i<newIndex;i++)
    {
      if (txtStr.at(i)=='"') insideString=!insideString;
      if (txtStr.at(i)=='\\') i++; // skip next character it is escaped
    }

    //printf("floatingIndex=%d strlen=%d autoBreak=%d\n",floatingIndex,strLen,options.autoBreak());
    if (strLen>options.breakThreshold()+5 && floatingIndex>options.breakThreshold() &&
        options.autoBreak()) // try to insert a split point
    {
      std::string_view splitText = txtStr.substr(skipIndex,newIndex-skipIndex);
      size_t splitLength = splitText.length();
      size_t offset=1;
      size_t i = splitText.find(',');
      if (i==std::string::npos) { i=splitText.find('<'); if (i!=std::string::npos) offset=0; }
      if (i==std::string::npos) { i=splitText.find("||"); if (i!=std::string::npos) offset=2; }
      if (i==std::string::npos) { i=splitText.find("&&"); if (i!=std::string::npos) offset=2; }
      if (i==std::string::npos) { i=splitText.find(">>"); if (i!=std::string::npos) offset=2; }
      if (i==std::string::npos) i=splitText.find('>');
      if (i==std::string::npos) i=splitText.find(' ');
      //printf("splitText=[%s] len=%d i=%d offset=%d\n",qPrint(splitText),splitLength,i,offset);
      if (i!=std::string::npos) // add a link-break at i in case of Html output
      {
        std::string_view part1 = splitText.substr(0,i+offset);
        out.writeString(part1,options.keepSpaces());
        out.writeBreak(options.indentLevel()==0 ? 0 : options.indentLevel()+1);
        std::string_view part2 = splitText.substr(i+offset);
        out.writeString(part2,options.keepSpaces());
        floatingIndex=splitLength-i-offset+matchLen;
      }
      else
      {
        out.writeString(splitText,options.keepSpaces());
      }
    }
    else
    {
      //ol.docify(txtStr.mid(skipIndex,newIndex-skipIndex));
      std::string_view part = txtStr.substr(skipIndex,newIndex-skipIndex);
      out.writeString(part,options.keepSpaces());
    }
    // get word from string
    std::string_view word=txtStr.substr(newIndex,matchLen);
    DString matchWord = substitute(substitute(word,"\\","::"),".","::");
    bool found=false;
    // check for argument name
    if (options.argumentList())
    {
      for (auto it1 = options.argumentList()->begin(); it1!=options.argumentList()->end(); ++it1)
      {
        if (it1->name == matchWord)
        {
          out.writeString(matchWord.data(),options.keepSpaces());
          found = true;
          break;
        }
      }
    }
    // check for template parameter name
    if (!found && !templateNames.empty())
    {
      std::string_view plainWord = word;
      while (!plainWord.empty() && plainWord.back()=='.') plainWord.remove_suffix(1); // parameter pack
      if (std::find(templateNames.begin(),templateNames.end(),plainWord)!=templateNames.end())
      {
        out.writeString(word,options.keepSpaces());
        found = true;
      }
    }
    //printf("linkifyText word=%s matchWord=%s scope=%s\n",
    //    qPrint(word),qPrint(matchWord),scope ? qPrint(scope->name()) : "<none>");
    SymbolResolver resolver(fileScope);
    // A scope operator directly following a template argument list, as in D<T>::X, refers to a member
    // of that (possibly dependent) type. When the class named before the matching '<' can be resolved,
    // look X up in that class instead of in the current scope. In all other cases the regular lookup is kept.
    size_t prefixEnd = newIndex; // end of the text before the scope operator, ignoring white space
    while (prefixEnd>0 && isspace(static_cast<unsigned char>(txtStr.at(prefixEnd-1)))) prefixEnd--;
    auto endsWithWord = [&](size_t endIdx,const char *w,size_t len)
    {
      if (endIdx<len || txtStr.compare(endIdx-len,len,w)!=0) return false;
      if (endIdx>len)
      {
        unsigned char c = static_cast<unsigned char>(txtStr.at(endIdx-len-1));
        if (isalnum(c) || c=='_' || c>=0x80) return false; // not a whole word
      }
      return true;
    };
    if (!insideString && !found && matchLen>2 && txtStr.at(newIndex)==':' && txtStr.at(newIndex+1)==':' &&
        prefixEnd>1 && txtStr.at(prefixEnd-1)=='>' && txtStr.at(prefixEnd-2)!='-')
    {
      const ClassDef *prefixCd = nullptr;
      size_t j = prefixEnd-1;
      int depth = 0;      // nesting of <...>
      int parenDepth = 0; // nesting of (...), '>' inside parentheses is an operator and not counted
      for (;;)
      {
        char c = txtStr.at(j);
        if (c==';' || c=='{' || c=='}') { j = std::string::npos; break; }
        if (c==')') parenDepth++;
        else if (c=='(')
        {
          if (parenDepth==0) { j = std::string::npos; break; } // unmatched '(', stop
          parenDepth--;
        }
        else if (parenDepth==0)
        {
          if (c=='>')
          {
            bool isArrow = j>0 && txtStr.at(j-1)=='-';
            bool isCompare = j+1<txtStr.length() && txtStr.at(j+1)=='=';
            size_t k = j;
            while (k>0 && isspace(static_cast<unsigned char>(txtStr.at(k-1)))) k--;
            bool isOperator = endsWithWord(k,"operator",8);
            if (!isArrow && !isCompare && !isOperator) depth++;
          }
          else if (c=='<' && --depth==0) break;
        }
        if (j==0) { j = std::string::npos; break; }
        j--;
      }
      if (j!=std::string::npos)
      {
        size_t e = j;
        while (e>0 && isspace(static_cast<unsigned char>(txtStr.at(e-1)))) e--;
        size_t b = e;
        while (b>0 && (isalnum(static_cast<unsigned char>(txtStr.at(b-1))) || txtStr.at(b-1)=='_' || txtStr.at(b-1)==':' ||
                       static_cast<unsigned char>(txtStr.at(b-1))>=0x80)) b--;
        size_t pb = b;
        while (pb>0 && isspace(static_cast<unsigned char>(txtStr.at(pb-1)))) pb--;
        // a name that starts with '::' or follows 'template' is not resolvable here, e.g. A<int>::C<T>::X
        bool qualified = endsWithWord(pb,"template",8);
        if (b<e && txtStr.at(b)!=':' && !qualified) prefixCd = resolver.resolveClass(scope,DString(txtStr.substr(b,e-b)));
      }
      if (prefixCd && prefixCd!=scope)
      {
        // only use the prefixed name if it can be found, otherwise keep the regular lookup
        DString candidate = prefixCd->name()+matchWord;
        SymbolResolver probe(fileScope);
        if (getClass(candidate) || getClass(candidate+"-p") || getConcept(candidate) || probe.resolveSymbol(scope,candidate))
        {
          matchWord = candidate;
        }
      }
    }
    if (!insideString && !found)
    {
      const ClassDef     *cd=nullptr;
      const ConceptDef   *cnd=nullptr;
      const Definition   *d=nullptr;
      //printf("** Match word '%s'\n",qPrint(matchWord));

      cd=resolver.resolveClass(scope,matchWord);
      const MemberDef *typeDef = resolver.getTypedef();
      if (typeDef) // First look at typedef then class, see bug 584184.
      {
        if (options.external() ? typeDef->isLinkable() : typeDef->isLinkableInProject())
        {
          if (typeDef->getOuterScope()!=self)
          {
            //printf("Found typedef %s word='%s'\n",qPrint(typeDef->name()),qPrint(word));
            out.writeLink(typeDef->getReference(),
                typeDef->getOutputFileBase(),
                typeDef->anchor(),
                word);
            found=true;
          }
        }
      }
      auto writeCompoundName = [&](const auto *cd_) {
        if (options.external() ? cd_->isLinkable() : cd_->isLinkableInProject())
        {
          if (self==nullptr || cd_->qualifiedName()!=self->qualifiedName())
          {
            //printf("Found compound %s word='%s'\n",qPrint(cd->name()),qPrint(word));
            out.writeLink(cd_->getReference(),cd_->getOutputFileBase(),cd_->anchor(),word);
            found=true;
          }
        }
      };

      if (found)
      {
        //printf("   -> skip\n");
      }
      else if (cd)
      {
        writeCompoundName(cd);
      }
      else if ((cd=getClass(matchWord)))
      {
        writeCompoundName(cd);
      }
      else if ((cd=getClass(matchWord+"-p"))) // search for Obj-C protocols as well
      {
        writeCompoundName(cd);
      }
      else if ((cnd=getConcept(matchWord))) // search for concepts
      {
        writeCompoundName(cnd);
      }
      else if ((d=resolver.resolveSymbol(scope,matchWord)))
      {
        writeCompoundName(d);
      }
      else
      {
        //printf("   -> nothing\n");
      }

      size_t m = matchWord.rfind("::");
      DString scopeName;
      if (scope &&
          (scope->definitionType()==Definition::TypeClass ||
           scope->definitionType()==Definition::TypeNamespace
          )
         )
      {
        scopeName=scope->name();
      }
      else if (m!=DString::npos)
      {
        scopeName = matchWord.left(m);
        matchWord = matchWord.mid(m+2);
      }

      //printf("ScopeName=%s\n",qPrint(scopeName));
      //if (!found) printf("Trying to link '%s' in '%s'\n",qPrint(word),qPrint(scopeName));
      if (!found)
      {
        GetDefInput input(scopeName,matchWord,DString());
        GetDefResult result = getDefs(input);
        if (result.found && result.md &&
            (options.external() ? result.md->isLinkable() : result.md->isLinkableInProject())
           )
        {
          //printf("Found ref scope=%s\n",d ? qPrint(d->name()) : "<global>");
          //ol.writeObjectLink(d->getReference(),d->getOutputFileBase(),
          //                       md->anchor(),word);
          if (result.md!=self && (self==nullptr || result.md->name()!=self->name()))
            // name check is needed for overloaded members, where getDefs just returns one
          {
            /* in case of Fortran scope and the variable is a non Fortran variable: don't link,
             * see also getLink in fortrancode.l
             */
            if (!(scope &&
                 (scope->getLanguage() == SrcLangExt::Fortran) &&
                 result.md->isVariable() &&
                 (result.md->getLanguage() != SrcLangExt::Fortran)
                )
               )
            {
              //printf("found symbol %s word='%s'\n",qPrint(result.md->name()),qPrint(word));
              out.writeLink(result.md->getReference(),result.md->getOutputFileBase(),
                  result.md->anchor(),word);
              found=true;
            }
          }
        }
      }
    }

    if (!found) // add word to the result
    {
      out.writeString(word,options.keepSpaces());
    }
    // set next start point in the string
    //printf("index=%d/%d\n",index,txtStr.length());
    skipIndex=index=newIndex+matchLen;
  }
  // add last part of the string to the result.
  std::string_view lastPart = txtStr.substr(skipIndex);
  out.writeString(lastPart,options.keepSpaces());
}
