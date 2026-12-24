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

#ifndef COMPILER_EXPLORER_OPTIONS_H
#define COMPILER_EXPLORER_OPTIONS_H

#include "dstring.h"
#include "containers.h"
#include <optional>

namespace CompilerExplorer
{
enum class Bridge
{
  link,
  iframe
};

struct Params
{
    Bridge      bridge      = Bridge::link;
    std::string clientState = "compiler_explorer";
};

using Options = std::optional<Params>;
bool    scanOption(Options &options, std::string_view input);
Options scanOptions(const StringVector &input);
DString asDoxygenOptionPure(const Options &options);
DString asDoxygenOption(const Options &options);

} // namespace CompilerExplorer

#endif