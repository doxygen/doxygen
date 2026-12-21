/******************************************************************************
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
#include "presentdocinclude.h"

// other includes
#include "compilerexplorerbridge.h"
#include "outputlist.h"
#include "textstream.h"

void presentDocInclude(
  TextStream                      &t,
  OutputCodeList                  &ci,
  const DString                   &text,
  const DString                   &extension,
  const CompilerExplorer::Options &compilerExplorer,
  const DocIncludeParseFunction   &parseCode,
  tagContent                       tag)
{
  if (compilerExplorer)
  {
    auto clientState = compilerExplorer->clientState;
    if (compilerExplorer->bridge == CompilerExplorer::Bridge::iframe && CompilerExplorer::canEmbed(clientState))
    {
      OutputCodeList dummy;
      parseCode(dummy);
      t << CompilerExplorer::linkIFrame(clientState, text, extension);
    }
    else
    {
      if (tag == tagContent::Yes)
        ci.startCodeFragment("CompilerExplorer");
      parseCode(ci);
      t << CompilerExplorer::linkHtml(clientState, text, extension);
      if (tag == tagContent::Yes)
        ci.endCodeFragment("CompilerExplorer");
    }
  }
  else
  {
    if (tag == tagContent::Yes)
      ci.startCodeFragment("DoxyCode");
    parseCode(ci);
    if (tag == tagContent::Yes)
      ci.endCodeFragment("DoxyCode");
  }
}
