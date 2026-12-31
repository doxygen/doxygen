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
#include "ceoptions.h"
#include "stringutil.h"

#include <string>

static const std::string g_ce_pure         = "ce";
static const std::string g_ce              = "ce:";
static const std::string g_ce_client_state = "ce_client_state:";

bool CompilerExplorer::isOption(std::string_view input)
{
  auto stripped = stripWhiteSpace(input);
  return stripped == g_ce_pure || startsWith(stripped, g_ce) || startsWith(stripped, g_ce_client_state);
}

#ifdef BUILD_COMPILER_EXPLORER_BRIDGE

#include "config.h"
#include <sstream>

static const std::string g_iframe          = "iframe";
static const std::string g_link            = "link";

static bool setBridge(CompilerExplorer::Options &options, CompilerExplorer::Bridge bridge)
{
  if (!Config_getBool(COMPILER_EXPLORER)) return true; // valid option, but the feature is disabled
  if (!options) options = CompilerExplorer::Params{};
  options->bridge = bridge;
  return true;
}

static bool setClientState(CompilerExplorer::Options &options, std::string_view clientState)
{
  if (!Config_getBool(COMPILER_EXPLORER)) return true; // valid option, but the feature is disabled
  if (!options) options = CompilerExplorer::Params{};
  options->clientState = clientState;
  return true;
}

// ---------------------------------------------------------------------------

bool CompilerExplorer::scanOption(Options &options, std::string_view input)
{
  auto stripped = stripWhiteSpace(input);
  if (stripped == g_ce_pure)
  {
    return setBridge(options, Bridge::Link);
  }
  if (startsWith(stripped, g_ce) && stripped.size() > g_ce.size())
  {
    if (g_iframe == stripped.substr(g_ce.size()))
    {
      return setBridge(options, Bridge::Iframe);
    }
    else
    {
      return setBridge(options, Bridge::Link);
    }
  }
  if (startsWith(stripped, g_ce_client_state) && stripped.size() > g_ce_client_state.size())
  {
    return setClientState(options, stripped.substr(g_ce_client_state.size()));
  }
  return false;
}


CompilerExplorer::Options CompilerExplorer::scanOptions(const StringVector &input)
{
  Options options;
  for (const auto &opt : input)
  {
    auto stripped = stripWhiteSpace(opt);
    if (stripped == g_ce_pure)
    {
      setBridge(options, Bridge::Link);
    }
    if (startsWith(stripped, g_ce) && stripped.size() > g_ce.size())
    {
      if (g_iframe == stripped.substr(g_ce.size()))
      {
        setBridge(options, Bridge::Iframe);
      }
      else
      {
        setBridge(options, Bridge::Link);
      }
    }
    if (startsWith(stripped, g_ce_client_state) && stripped.size() > g_ce_client_state.size())
    {
      setClientState(options, stripped.substr(g_ce_client_state.size()));
    }
  }
  return options;
}

DString CompilerExplorer::asDoxygenOptionPure(const Options &options)
{
  return g_ce + (options->bridge == Bridge::Iframe ? g_iframe : g_link) + "," +
         g_ce_client_state + options->clientState;
}
DString CompilerExplorer::asDoxygenOption(const Options &options)
{
  if (!options) return {};
  return "{" + asDoxygenOptionPure(options) + "}";
}

#else // !BUILD_COMPILER_EXPLORER_BRIDGE

bool CompilerExplorer::scanOption(Options &options, std::string_view input)
{
  return {};
}
CompilerExplorer::Options CompilerExplorer::scanOptions(const StringVector &input)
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

#endif // BUILD_COMPILER_EXPLORER_BRIDGE
