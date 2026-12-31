/******************************************************************************
 *
 * Copyright (C) 1997-2022 by Dimitri van Heesch.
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

/** @file
 *  @brief Javascript based search engine.
 */

#ifndef SEARCHINDEX_JS_H
#define SEARCHINDEX_JS_H

#include <array>
#include <functional>
#include <map>
#include <string>
#include <variant>
#include <vector>

#include "dstring.h"

#define SEARCH_INDEX_ENTRIES \
  SEARCH_INDEX_ENTRY(ALL,         all,         theTranslator->trAll()) \
  SEARCH_INDEX_ENTRY(CLASSES,     classes,     theTranslator->trClasses()) \
  SEARCH_INDEX_ENTRY(INTERFACES,  interfaces,  theTranslator->trSliceInterfaces()) \
  SEARCH_INDEX_ENTRY(STRUCTS,     structs,     theTranslator->trStructs()) \
  SEARCH_INDEX_ENTRY(RECORDS,     records,     theTranslator->trRecords()) \
  SEARCH_INDEX_ENTRY(EXCEPTIONS,  exceptions,  theTranslator->trExceptions()) \
  SEARCH_INDEX_ENTRY(NAMESPACES,  namespaces,  Config_getBool(OPTIMIZE_OUTPUT_SLICE) ? \
                                               theTranslator->trModules() : \
                                               theTranslator->trNamespace(true,false)) \
  SEARCH_INDEX_ENTRY(FILES,       files,       theTranslator->trFile(true,false)) \
  SEARCH_INDEX_ENTRY(FUNCTIONS,   functions,   Config_getBool(OPTIMIZE_OUTPUT_SLICE) ? \
                                               theTranslator->trOperations() : \
                                               theTranslator->trFunctions()) \
  SEARCH_INDEX_ENTRY(VARIABLES,   variables,   Config_getBool(OPTIMIZE_OUTPUT_SLICE) ? \
                                               theTranslator->trConstants() : \
                                               theTranslator->trVariables()) \
  SEARCH_INDEX_ENTRY(TYPEDEFS,    typedefs,    theTranslator->trTypedefs()) \
  SEARCH_INDEX_ENTRY(SEQUENCES,   sequences,   theTranslator->trSequences()) \
  SEARCH_INDEX_ENTRY(DICTIONARIES,dictionaries,theTranslator->trDictionaries()) \
  SEARCH_INDEX_ENTRY(ENUMS,       enums,       theTranslator->trEnumerations()) \
  SEARCH_INDEX_ENTRY(ENUMVALUES,  enumvalues,  theTranslator->trEnumerationValues()) \
  SEARCH_INDEX_ENTRY(PROPERTIES,  properties,  theTranslator->trProperties()) \
  SEARCH_INDEX_ENTRY(EVENTS,      events,      theTranslator->trEvents()) \
  SEARCH_INDEX_ENTRY(RELATED,     related,     theTranslator->trFriends()) \
  SEARCH_INDEX_ENTRY(DEFINES,     defines,     theTranslator->trDefines()) \
  SEARCH_INDEX_ENTRY(GROUPS,      groups,      theTranslator->trGroup(true,false)) \
  SEARCH_INDEX_ENTRY(PAGES,       pages,       theTranslator->trPage(true,false)) \
  SEARCH_INDEX_ENTRY(CONCEPTS,    concepts,    theTranslator->trConcept(true,false)) \
  SEARCH_INDEX_ENTRY(MODULES,     modules,     theTranslator->trModule(true,false))

enum SearchIndices
{
#define SEARCH_INDEX_ENTRY(index, name, func) SEARCH_INDEX_##index,
  SEARCH_INDEX_ENTRIES
#undef SEARCH_INDEX_ENTRY
  NUM_SEARCH_INDICES
};

class SectionInfo;
class Definition;

//DString searchId(const Definition *d);
DString searchName(const Definition *d);

//! Searchable term
struct SearchTerm
{
  using LinkInfo = std::variant<std::monostate,const Definition *,const SectionInfo *>;
  SearchTerm(const DString &w,const Definition *d)  : word(w.str()), info(d)  { makeTitle(); }
  SearchTerm(const DString &w,const SectionInfo *s) : word(w.str()), info(s)  { makeTitle(); }
  DString word;                 //!< lower case word that is indexed (e.g. name of a symbol, or word from a title)
  DString title;                //!< title to show in the output for this search result
  LinkInfo info;                 //!< definition to link to
  DString termEncoded() const;  //!< encoded version of the search term
private:
  void makeTitle();
};

//! List of search terms
using SearchIndexList = std::vector<SearchTerm>;

//! Map of search terms for a given starting letter
using SearchIndexMap  = std::map<std::string,SearchIndexList>; // key is starting letter of a term (UTF-8).

//! Table entry to allow filtering the search results per category
struct SearchIndexInfo
{
  void add(const SearchTerm &term);
  DString name;
  std::function<DString()> getText;
  SearchIndexMap symbolMap;
};

void createJavaScriptSearchIndex();
void writeJavaScriptSearchIndex();
const std::array<SearchIndexInfo,NUM_SEARCH_INDICES> &getSearchIndices();

#endif
