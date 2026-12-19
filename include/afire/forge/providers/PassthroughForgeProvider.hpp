#pragma once

#include "afire/forge/providers/IForgePromptProvider.hpp"

namespace Afire {

/** Treats prompt text as ForgeLang source (no LLM). */
class PassthroughForgeProvider final : public IForgePromptProvider {
public:
    [[nodiscard]] ForgePromptResult Request(const ForgePrompt& prompt) override;
};

}  // namespace Afire
