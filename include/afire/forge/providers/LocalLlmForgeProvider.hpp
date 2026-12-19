#pragma once

#include "afire/forge/providers/IForgePromptProvider.hpp"

namespace Afire {

/**
 * Local LLM provider stub. Enabled when <c>AFIRE_ENABLE_FORGE_LOCAL_LLM</c> is defined at compile time;
 * otherwise returns a structured provider error (callers should use Passthrough or HttpCloud).
 */
class LocalLlmForgeProvider final : public IForgePromptProvider {
public:
    [[nodiscard]] ForgePromptResult Request(const ForgePrompt& prompt) override;
};

}  // namespace Afire
