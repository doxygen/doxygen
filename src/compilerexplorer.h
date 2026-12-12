#ifndef COMPILER_EXPLORER_H
#define COMPILER_EXPLORER_H

#include "dstring.h"
#include "containers.h"
#include <optional>

namespace CompilerExplorer
{
DString UrlFor(const DString& godboltClientStateTemplateName, const DString& fragmentRaw, const DString& extension);
bool CanEmbedd(const DString &godboltClientStateTemplateName);
DString EmbeddUrlFor(const DString& godboltClientStateTemplateName, const DString& fragmentRaw, const DString& extension);
DString LinkHtml(const DString& godboltClientStateTemplateName, const DString& fragmentRaw, const DString& extension);
DString LinkIFrame(const DString &godboltClientStateTemplateName, const DString &fragmentRaw, const DString &extension);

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
DString asDoxygenOption(const DString& pure);

}

#endif