/******************************************************************************
 *
 * Copyright (C) 1997-2015 by Dimitri van Heesch.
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

#ifndef COMMENTSCAN_H
#define COMMENTSCAN_H

#include <memory>
#include <stack>

#include "construct.h"
#include "types.h"

class Entry;
class OutlineParserInterface;

class GuardedSection
{
  public:
    GuardedSection(bool parentVisible)
      : m_parentVisible(parentVisible) {}
    void setEnabled(bool enabled) { m_enabled = enabled; }
    bool isEnabled() const { return m_enabled; }
    void setEnabledFound() { m_enabledFound = true; }
    bool isEnabledFound() const { return m_enabledFound; }
    bool parentVisible() const { return m_parentVisible; }
    void setElse() { m_hasElse = true; }
    bool hasElse() const { return m_hasElse; }

  private:
    bool m_parentVisible;
    bool m_enabledFound = false;
    bool m_enabled = false;
    bool m_hasElse = false;
};

using GuardedSectionStack = std::stack<GuardedSection>;

/** @file
 *  @brief Interface for the comment block scanner */

class CommentScanner
{
  public:
    CommentScanner();
   ~CommentScanner();
    NON_COPYABLE(CommentScanner)

    /** Invokes the comment block parser with the request to parse a
     *  single comment block.
     *  @param[in] parser The language parse that invoked this function.
     *         The comment block parse may invoke
     *         ParserInterface::parsePrototype() in order to parse
     *         the argument of a @@fn command.
     *  @param[in] curEntry The Entry to which the comment block belongs.
     *         Any information (like documentation) that is found in
     *         the comment block will be stored in this entry.
     *  @param[in] comment A string representing the actual comment block.
     *         Note that leading *'s are already stripped from the comment block.
     *  @param[in] fileName The name of the file in which the comment is found.
     *         Mainly used for producing warnings.
     *  @param[in,out] lineNr The line number at which the comment block was found.
     *         When the function returns it will be set to the last line parsed.
     *  @param[in] isBrief true iff this comment block represents a brief description.
     *  @param[in] isJavadocStyle true iff this comment block is in "Javadoc" style.
     *         This means that it starts as a brief description until the end of
     *         the sentences is found and then proceeds as a detailed description.
     *  @param[in] isInbody true iff this comment block is located in the body of
     *         a function.
     *  @param[in,out] prot The protection level in which this comment block was
     *         found. Commands in the comment block may override this.
     *  @param[in,out] position The character position within \a comment where the
     *         comment block starts. Typically used in case the comment block
     *         contains multiple structural commands.
     *  @param[out] newEntryNeeded Boolean that is true if the comment block parser
     *         finds that a the comment block finishes the entry and a new one
     *         needs to be started.
     *  @param[in] markdownEnabled Indicates if markdown specific processing should be done.
     *  @param[inout] guards Tracks nested conditional sections (if,ifnot,..)
     *  @returns true if the comment requires further processing. The
     *         parameter \a newEntryNeeded will typically be true in this case and
     *         \a position will indicate the offset inside the \a comment string
     *         where to proceed parsing. false indicates no further processing is
     *         needed.
     */
    bool parseCommentBlock(OutlineParserInterface *parser,
                           Entry *curEntry,
                           const DString &comment,
                           const DString &fileName,
                           int  &lineNr,
                           bool isBrief,
                           bool isJavadocStyle,
                           bool isInbody,
                           Protection &prot,
                           int &position,
                           bool &newEntryNeeded,
                           bool markdownEnabled,
                           GuardedSectionStack *guards
                          );
    void initGroupInfo(Entry *entry);
    void enterFile(const DString &fileName,int lineNr);
    void leaveFile(const DString &fileName,int lineNr);
    void enterCompound(const DString &fileName,int line,const DString &name);
    void leaveCompound(const DString &fileName,int line,const DString &name);
    void open(Entry *e,const DString &fileName,int line,bool implicit=false);
    void close(Entry *e,const DString &fileName,int line,bool foundInline,bool implicit=false);
    static bool isCommand(const DString &cmdName);
    void addDeprecatedDocs(Entry *current,const DString &fileName,int line,OutlineParserInterface *parser);
    void addNodiscardDocs(Entry *current,size_t attrStart,const DString &fileName,int line,OutlineParserInterface *parser);
  private:
    DString parseAttributeMessage(const DString &rawDoc,const DString &fileName,int line,OutlineParserInterface *parser);
    struct Private;
    std::unique_ptr<Private> p;
};

#endif
