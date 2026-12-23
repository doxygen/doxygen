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
#include "compilerexplorer.h"
#ifdef BUILD_COMPILER_EXPLORER_BRIDGE

#include "config.h"
#include "fileinfo.h"
#include "stringutil.h"
#include "util.h"

#include <base64.h>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <json.hpp>
#include <sstream>
#include <string>
#include <unordered_map>

using namespace CompilerExplorer;
using json = nlohmann::json;

namespace
{
auto defaultClientStateTemplate = json::parse(
  R"json({
  "sessions": [
    {
      "id": 1,
      "language": "c++",
      "source": "",
      "compilers": [],
      "executors": [
        {
          "compiler": {
            "id": "clang_trunk",
            "libs": [],
            "options": "-std=c++23"
          }
        }
      ]
    }
  ]
}
)json");

std::unordered_map<std::string, std::string> extensionToLanguageIDMap = {
  { ".cpp", "c++" },
  { ".cc", "c++" },
  { ".cxx", "c++" },
  { ".hpp", "c++" },
  { ".c", "c" },
  { ".h", "c" },
  { ".rs", "rust" },
  { ".go", "go" },
  { ".py", "python" },
  { ".java", "java" },
  { ".cs", "csharp" },
  { ".ts", "typescript" },
  { ".js", "javascript" },
  { ".swift", "swift" },
  { ".kt", "kotlin" },
  { ".kts", "kotlin" },
  { ".zig", "zig" },
  { ".dart", "dart" },
  { ".scala", "scala" },
  { ".rb", "ruby" },
  { ".lua", "lua" },
  { ".hs", "haskell" },
  { ".lhs", "haskell" },
  { ".ml", "ocaml" },
  { ".fs", "fsharp" },
  { ".ex", "elixir" },
  { ".exs", "elixir" },
  { ".erl", "erlang" },
  { ".clj", "clojure" },
  { ".f90", "fortran" },
  { ".f95", "fortran" },
  { ".f03", "fortran" },
  { ".d", "d" },
  { ".nim", "nim" },
  { ".v", "v" },
  { ".jl", "julia" },
  { ".m", "objc" },
  { ".mm", "objc++" },
  { ".cu", "cuda" },
  { ".sol", "solidity" },
  { ".asm", "assembly" },
  { ".s", "assembly" },
  { ".ll", "llvm" },
  { ".pas", "pascal" },
  { ".ada", "ada" },
  { ".adb", "ada" },
  { ".ads", "ada" },
  { ".cob", "cobol" },
  { ".cbl", "cobol" },
  { ".vb", "vb" }
};

std::string extensionToLanguge(const std::string &extension)
{
  if (auto found = extensionToLanguageIDMap.find(extension); found != extensionToLanguageIDMap.end())
  {
    return found->second;
  }
  return "c++";
}

template <typename Entry>
std::optional<json> readFile(const Entry &entry, const DString &clientStateTemplateName)
{
  auto withJsonExtension = clientStateTemplateName + ".json";
  if (entry.is_regular_file() && entry.path().filename().string() == withJsonExtension)
    return json::parse(fileToString(entry.path().string()));
  return {};
}

json ClientStateTemplateFor(const DString &clientStateTemplateName, const DString &extension)
{
  namespace fs           = std::filesystem;
  StringVector inputDirs = Config_getList(COMPILER_EXPLORER_PATH);
  for (const auto &dir : inputDirs)
  {
    FileInfo fi(dir);
    auto     path = fi.absFilePath();
    if (Config_getBool(RECURSIVE))
      for (const auto &entry : fs::recursive_directory_iterator(path))
      {
        if (auto found = readFile(entry, clientStateTemplateName))
          return *found;
      }
    else
    {
      for (const auto &entry : fs::directory_iterator(path))
        if (auto found = readFile(entry, clientStateTemplateName))
          return *found;
    }
  }
  auto clientStateTemplate                       = defaultClientStateTemplate;
  clientStateTemplate["sessions"][0]["language"] = extensionToLanguge(extension.c_str());
  return clientStateTemplate;
}

std::string ClientStateFor(json clientState, const DString &fragment)
{
  clientState["sessions"][0]["source"] = fragment.c_str();
  return clientState.dump();
}

} // namespace

DString CompilerExplorer::urlFor(const DString &clientStateTemplateName, const DString &fragmentRaw, const DString &extension)
{
  DString request             = "https://godbolt.org/clientstate/";
  auto    clientStateTemplate = ClientStateTemplateFor(clientStateTemplateName, extension);
  auto    clientState         = ClientStateFor(clientStateTemplate, fragmentRaw.view());
  auto    clientState64       = base64_encode(clientState, true);
  return request + clientState64;
}
namespace
{
using json = nlohmann::json;

bool isSimpleRisonId(const std::string &s)
{
  if (s.empty()) return false;
  if (std::isdigit(static_cast<unsigned char>(s[0])) || s[0] == '-') return false;
  for (unsigned char c : s)
  {
    if (!std::isalnum(c) && c != '_' && c != '.' && c != '/' && c != '~' && c != '-')
    {
      return false;
    }
  }
  return true;
}

std::string toRison(const json &j)
{
  if (j.is_null()) return "!n";
  if (j.is_boolean()) return j.get<bool>() ? "!t" : "!f";
  if (j.is_number()) return j.dump();
  if (j.is_string())
  {
    const std::string &s = j.get_ref<const std::string &>();
    if (isSimpleRisonId(s)) return s;
    std::string out = "'";
    for (char c : s)
    {
      if (c == '\'' || c == '!') out += '!';
      out += c;
    }
    out += '\'';
    return out;
  }
  if (j.is_array())
  {
    std::string out = "!(";
    for (size_t i = 0; i < j.size(); ++i)
    {
      if (i > 0) out += ',';
      out += toRison(j[i]);
    }
    return out + ')';
  }
  if (j.is_object())
  {
    std::string out   = "(";
    bool        first = true;
    for (const auto &[k, v] : j.items())
    {
      if (!first) out += ',';
      first              = false;
      std::string keyStr = isSimpleRisonId(k) ? k : toRison(json(k));
      out += keyStr + ":" + toRison(v);
    }
    return out + ')';
  }
  return "";
}

std::string urlEncodeRison(const std::string &rison)
{
  std::string encoded;
  for (unsigned char c : rison)
  {
    if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~' ||
        c == '!' || c == '\'' || c == '(' || c == ')' || c == ',' || c == ':' || c == '/')
    {
      encoded += static_cast<char>(c);
    }
    else if (c == ' ')
    {
      encoded += "%20";
    }
    else
    {
      char buf[4];
      std::snprintf(buf, sizeof(buf), "%%%02X", c);
      encoded += buf;
    }
  }
  return encoded;
}

// ClientState into GoldenLayout for /e#
std::string buildEmbedUrlFromClientState(const json &clientState)
{
  const auto &session    = clientState["sessions"][0];
  int         sessionId  = session.value("id", 1);
  std::string lang       = session.value("language", "c++");
  std::string source     = session.value("source", "");

  const auto &execObj    = session["executors"][0];

  const auto &compiler   = execObj["compiler"];
  std::string compilerId = compiler.value("id", "clang_trunk");
  std::string options    = compiler.value("options", "");
  json        libs       = compiler.value("libs", json::array());

  json        glState    = {
    //
    { "g", json::array({
             //
             {
               //
               { "g", json::array({
                        //
                        {
                          //
                          { "k", 50 },  //
                          { "l", "4" }, //
                          { "n", "0" }, //
                          { "o", "" },  //
                          { "s", 0 },   //
                          { "t", "0" }  //
                        },              //
                        {
                          //
                          { "k", 50 },  //
                          { "l", "4" }, //
                          { "m", 100 }, //
                          { "n", "0" }, //
                          { "o", "" },  //
                          { "s", 0 },   //
                          { "t", "0" }  //
                        } //
                      }) },  //
               { "l", "2" }, //
               { "n", "0" }, //
               { "o", "" },  //
               { "t", "0" }  //
             } //
           }) },     //
    { "version", 4 } //
  }; //

  json glState_low0 = json::array({
                                   //
                                   {
                                     //
                                     { "h", "codeEditor" }, //
                                     { "i", {
                                              //
                                              { "filename", std::to_string(sessionId) },  //
                                              { "fontScale", 14 },                        //
                                              { "id", sessionId },                        //
                                              { "lang", lang },                           //
                                              { "source", source }                        //
                                            } },                                          //
                                     { "l", "5" },                                        //
                                     { "n", "0" },                                        //
                                     { "o", "C++ source #" + std::to_string(sessionId) }, //
                                     { "t", "0" }                                         //
                                   } //
                                 });
  json glState_low1 = json::array({
                                   //
                                   {
                                     //
                                     { "h", "executor" }, //
                                     { "i", {
                                              //
                                              { "argsPanelShown", false },                    //
                                              { "compilationPanelShown", false },             //
                                              { "compiler", compilerId },                     //
                                              { "compilerOutShown", false },                  //
                                              { "execArgs", execObj.value("arguments", "") }, //
                                              { "execStdin", execObj.value("stdin", "") },    //
                                              { "fontScale", 14 },                            //
                                              { "lang", lang },                               //
                                              { "libs", libs },                               //
                                              { "options", options },                         //
                                              { "overrides", json::array() },                 //
                                              { "runtimeTools", json::array() },              //
                                              { "source", sessionId },                        //
                                              { "stdinPanelShown", false },                   //
                                              { "wrap", false }                               //
                                            } },                                              //
                                     { "l", "5" },                                            //
                                     { "n", "0" },                                            //
                                     { "o", "Executor " + compilerId },                       //
                                     { "t", "0" }                                             //
                                   } //
                                 });

  glState["hideEditorToolbars"] = true;

  glState["g"][0]["g"][0]["g"] = glState_low0;
  glState["g"][0]["g"][1]["g"] = glState_low1;

  std::string risonBody         = toRison(glState);
  if (risonBody.size() >= 2 && risonBody.front() == '(' && risonBody.back() == ')')
  {
    risonBody = risonBody.substr(1, risonBody.size() - 2);
  }

  std::string baseUrl = "https://godbolt.org";
  baseUrl += "/e#";
  return baseUrl + urlEncodeRison(risonBody);
}

} // namespace

bool CompilerExplorer::canEmbed(const DString &clientStateTemplateName)
{
  auto clientState = ClientStateTemplateFor(clientStateTemplateName, "");
  if (clientState["sessions"].size() > 1u)
    return false;
  const auto &session0 = clientState["sessions"][0];
  if (!session0.contains("executors") || session0["executors"].size() != 1u)
    return false;
  return true;
}

DString CompilerExplorer::embedUrlFor(const DString &clientStateTemplateName, const DString &fragmentRaw, const DString &extension)
{
  auto clientState                     = ClientStateTemplateFor(clientStateTemplateName, extension);
  clientState["sessions"][0]["source"] = fragmentRaw.c_str();
  return buildEmbedUrlFromClientState(clientState);
}


DString CompilerExplorer::linkHtml(const DString &clientStateTemplateName, const DString &fragmentRaw, const DString &extension)
{
  return R"html(<a href=")html" + CompilerExplorer::urlFor(clientStateTemplateName, fragmentRaw, extension) + //
         R"html(" 
                  style="position: absolute; top: 0; right: 35px;
                  display: inline-flex; align-items: center; gap: 6px; text-decoration: none;">
            <svg width="16" height="16" viewBox="0 0 24 24" fill="currentColor" aria-hidden="true">
              <path d="M19.14 12.94c.04-.3.06-.61.06-.94 0-.32-.02-.64-.07-.94l2.03-1.58a.49.49 0 0 0 .12-.61l-1.92-3.32a.488.488 0 0 0-.59-.22l-2.39.96c-.5-.38-1.03-.7-1.62-.94l-.36-2.54a.484.484 0 0 0-.48-.41h-3.84c-.24 0-.43.17-.47.41l-.36 2.54c-.59.24-1.13.57-1.62.94l-2.39-.96c-.22-.08-.47 0-.59.22L2.74 8.87c-.12.21-.08.47.12.61l2.03 1.58c-.05.3-.09.63-.09.94s.02.64.07.94l-2.03 1.58a.49.49 0 0 0-.12.61l1.92 3.32c.12.22.37.29.59.22l2.39-.96c.5.38 1.03.7 1.62.94l.36 2.54c.05.24.24.41.48.41h3.84c.24 0 .44-.17.47-.41l.36-2.54c.59-.24 1.13-.56 1.62-.94l2.39.96c.22.08.47 0 .59-.22l1.92-3.32c.12-.22.07-.47-.12-.61l-2.01-1.58zM12 15.6c-1.98 0-3.6-1.62-3.6-3.6s1.62-3.6 3.6-3.6 3.6 1.62 3.6 3.6-1.62 3.6-3.6 3.6z"/>
            </svg>
            <span>Run on Compiler Explorer</span>
          </a>)html";
}

DString CompilerExplorer::linkIFrame(const DString &clientStateTemplateName, const DString &fragmentRaw, const DString &extension)
{
  return R"html(<iframe width="100%" height="350px" src=")html" +
         CompilerExplorer::embedUrlFor(clientStateTemplateName, fragmentRaw, extension) +
         R"html("></iframe>)html";
}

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

DString CompilerExplorer::urlFor(const DString &clientStateTemplateName, const DString &fragmentRaw, const DString &extension)
{
  return {};
}
bool CompilerExplorer::canEmbed(const DString &clientStateTemplateName)
{
  return {};
}
DString CompilerExplorer::embedUrlFor(const DString &clientStateTemplateName, const DString &fragmentRaw, const DString &extension)
{
  return {};
}
DString CompilerExplorer::linkHtml(const DString &clientStateTemplateName, const DString &fragmentRaw, const DString &extension)
{
  return {};
}
DString CompilerExplorer::linkIFrame(const DString &clientStateTemplateName, const DString &fragmentRaw, const DString &extension)
{
  return {};
}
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
