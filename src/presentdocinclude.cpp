/******************************************************************************
 *
 * Copyright (C) 1997-2020 by Dimitri van Heesch.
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
#include "compilerexplorer.h"
#include "outputlist.h"
#include "textstream.h"

void presentDocInclude(
  TextStream                      &t,
  OutputCodeList                  &ci,
  const DString                   &text,
  const DString                   &extension,
  const CompilerExplorer::Options &compiler_explorer,
  const DocIncludeParseFunction   &parseCode,
  tagContent                       tag)
{
  if (compiler_explorer)
  {
    auto clientState = compiler_explorer->clientState;
    if (compiler_explorer->bridge == CompilerExplorer::Bridge::iframe && CompilerExplorer::CanEmbedd(clientState))
    {
      OutputCodeList dummy;
      parseCode(dummy);
      t << CompilerExplorer::LinkIFrame(clientState, text, extension);
    }
    else
    {
      if (tag == tagContent::Yes)
        ci.startCodeFragment("CompilerExplorer");
      parseCode(ci);
      t << CompilerExplorer::LinkHtml(clientState, text, extension);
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
