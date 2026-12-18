#pragma once

#include "spark/core/SharedPtr.hpp"
#include "spark/core/Utf8String.hpp"
#include "spark/forge/ForgeDiagnostics.hpp"
#include "spark/scene/texture/Texture2D.hpp"

namespace Spark {

struct ForgePrompt {
    Utf8String text;
    SharedPtr<Texture2D> referenceImage;
    Utf8String styleHints;
};

struct ForgePromptResult {
    bool ok = false;
    Utf8String forgeScript;
    ForgeDiagnosticList diagnostics{};
};

/** Pluggable text/image → ForgeLang provider (cloud, local LLM, or passthrough). */
class IForgePromptProvider {
public:
    virtual ~IForgePromptProvider() = default;
    [[nodiscard]] virtual ForgePromptResult Request(const ForgePrompt& prompt) = 0;
};

}  // namespace Spark
