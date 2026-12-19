#pragma once

#include "afire/core/SharedPtr.hpp"
#include "afire/core/Utf8String.hpp"
#include "afire/forge/ForgeDiagnostics.hpp"
#include "afire/scene/texture/Texture2D.hpp"

namespace Afire {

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

}  // namespace Afire
