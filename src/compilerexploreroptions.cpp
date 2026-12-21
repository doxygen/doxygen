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

static const std::string iframe = "iframe";
static const std::string link   = "link";

Params                   interpretOne(const std::string &value)
{
  if (value == iframe)
    return { Bridge::iframe, "compiler_explorer" };
  else if (value == link)
    return { Bridge::link, "compiler_explorer" };
  else
    return { Bridge::link, value };
}

} // namespace

Options CompilerExplorer::scanOptions(const std::string &input)
{
  if (!Config_getBool(COMPILER_EXPLORER))
    return {};

  std::string_view prefix = "compiler_explorer";

  auto             start  = input.find(prefix);
  if (start == std::string::npos)
    return {};
  auto rest = input.substr(start + prefix.size());
  if (!rest.empty() && rest[0] == '=')
  {
    rest = rest.substr(1);
    if (rest.empty())
      return {};
    if (rest[0] == '(' && input.back() == ')')
    {
      std::string        inner = rest.substr(1, rest.size() - 2);
      std::istringstream parser(inner);
      std::string        bridgeOpt;
      std::string        clientState;
      if (std::getline(parser, bridgeOpt, ';'))
      {
        if (std::getline(parser, clientState) && !bridgeOpt.empty() && !clientState.empty())
          return { { bridgeOpt == iframe ? Bridge::iframe : Bridge::link, clientState } };
        if (!bridgeOpt.empty() && parser.eof())
          return interpretOne(bridgeOpt);
      }
    }
    else
    {
      std::string        value;
      std::istringstream parser(rest);
      std::getline(parser, value);
      if (!value.empty())
        return interpretOne(value);
    }
  }
  return { { Bridge::link, "compiler_explorer" } };
}

Options CompilerExplorer::scanOptions(const StringVector &input)
{
  for (const auto &opt : input)
    if (auto found = scanOptions(std::string{ stripWhiteSpace(opt) }))
      return found;
  return {};
}

DString CompilerExplorer::asDoxygenOption(const DString &pure)
{
  if (pure.empty())
    return {};
  return "{" + pure + "}";
}

#else

using namespace CompilerExplorer;

Options CompilerExplorer::scanOptions(const std::string &input)
{
  return {};
}
Options CompilerExplorer::scanOptions(const StringVector &input)
{
  return {};
}
DString CompilerExplorer::asDoxygenOption(const DString &pure)
{
  return {};
}

#endif
