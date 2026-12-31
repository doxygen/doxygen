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

#ifndef CE_OPTIONS_H
#define CE_OPTIONS_H

#include "dstring.h"
#include "containers.h"
#include <optional>

namespace CompilerExplorer
{

enum class Bridge
{
  Link,
  Iframe
};

struct Params
{
  Bridge      bridge      = Bridge::Link;
  std::string clientState = "compiler_explorer";
};

using Options = std::optional<Params>;
/** Returns true if \a input is a Compiler Explorer option, even if Doxygen is built without support for it. */
bool    isOption(std::string_view input);
bool    scanOption(Options &options, std::string_view input);
Options scanOptions(const StringVector &input);
DString asDoxygenOptionPure(const Options &options);
DString asDoxygenOption(const Options &options);

} // namespace CompilerExplorer

#endif // CE_OPTIONS_H
