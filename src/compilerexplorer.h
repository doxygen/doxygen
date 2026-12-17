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

#ifndef COMPILER_EXPLORER_H
#define COMPILER_EXPLORER_H

#include "dstring.h"
#include "containers.h"
#include <optional>

namespace CompilerExplorer
{
DString urlFor(const DString &godboltClientStateTemplateName, const DString &fragmentRaw, const DString &extension);
bool    canEmbed(const DString &godboltClientStateTemplateName);
DString embedUrlFor(const DString &godboltClientStateTemplateName, const DString &fragmentRaw, const DString &extension);
DString linkHtml(const DString &godboltClientStateTemplateName, const DString &fragmentRaw, const DString &extension);
DString linkIFrame(const DString &godboltClientStateTemplateName, const DString &fragmentRaw, const DString &extension);

enum class Bridge
{
  link,
  iframe
};

struct Params
{
    Bridge      bridge;
    std::string clientState;
};

using Options = std::optional<Params>;
Options scanOptions(const std::string &input);
Options scanOptions(const StringVector &input);
DString asDoxygenOption(const DString &pure);

} // namespace CompilerExplorer

#endif