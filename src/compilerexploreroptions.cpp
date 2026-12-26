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
#include "compilerexploreroptions.h"
#ifdef BUILD_COMPILER_EXPLORER_BRIDGE

#include "config.h"
#include <sstream>
#include "stringutil.h"

#include <string>

using namespace CompilerExplorer;

namespace
{

static const std::string ce_pure         = "ce";
static const std::string ce              = "ce:";
static const std::string ce_client_state = "ce_client_state:";
static const std::string iframe          = "iframe";
static const std::string link            = "link";

Params                   interpretOne(const std::string &value)
{
  if (value == iframe)
    return { Bridge::iframe, "compiler_explorer" };
  else if (value == link)
    return { Bridge::link, "compiler_explorer" };
  else
    return { Bridge::link, value };
}

bool setBridge(Options &options, Bridge bridge)
{
  if (!options) options = Params{};
  options->bridge = bridge;
  return true;
}
bool setClientState(Options &options, std::string_view clientState)
{
  if (!options) options = Params{};
  options->clientState = clientState;
  return true;
}

} // namespace

bool CompilerExplorer::scanOption(Options &options, std::string_view input)
{
  auto stripped = stripWhiteSpace(input);
  if (stripped == ce_pure)
  {
    return setBridge(options, Bridge::link);
  }
  if (startsWith(stripped, ce) && stripped.size() > ce.size())
  {
    if (iframe == stripped.substr(ce.size()))
    {
      return setBridge(options, Bridge::iframe);
    }
    else
    {
      return setBridge(options, Bridge::link);
    }
  }
  if (startsWith(stripped, ce_client_state) && stripped.size() > ce_client_state.size())
  {
    return setClientState(options, stripped.substr(ce_client_state.size()));
  }
  return false;
}


Options CompilerExplorer::scanOptions(const StringVector &input)
{
  Options options;
  for (const auto &opt : input)
  {
    auto stripped = stripWhiteSpace(opt);
    if (stripped == ce_pure)
    {
      setBridge(options, Bridge::link);
    }
    if (startsWith(stripped, ce) && stripped.size() > ce.size())
    {
      if (iframe == stripped.substr(ce.size()))
      {
        setBridge(options, Bridge::iframe);
      }
      else
      {
        setBridge(options, Bridge::link);
      }
    }
    if (startsWith(stripped, ce_client_state) && stripped.size() > ce_client_state.size())
    {
      setClientState(options, stripped.substr(ce_client_state.size()));
    }
  }
  return options;
}

DString CompilerExplorer::asDoxygenOptionPure(const Options &options)
{
  return ce + (options->bridge == Bridge::iframe ? iframe : link) + "," +
         ce_client_state + options->clientState;
}
DString CompilerExplorer::asDoxygenOption(const Options &options)
{
  if (!options)
    return {};
  return "{" + asDoxygenOptionPure(options) + "}";
}

#else

using namespace CompilerExplorer;

bool CompilerExplorer::scanOption(Options &options, std::string_view input)
{
  return {};
}
Options CompilerExplorer::scanOptions(const StringVector &input)
{
  return {};
}
DString CompilerExplorer::asDoxygenOptionPure(const Options &options)
{
  return {};
}
DString CompilerExplorer::asDoxygenOption(const Options &pure)
{
  return {};
}

#endif
