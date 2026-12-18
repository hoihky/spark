#pragma once

#include "spark/forge/providers/IForgePromptProvider.hpp"

namespace Spark {

/** Treats prompt text as ForgeLang source (no LLM). */
class PassthroughForgeProvider final : public IForgePromptProvider {
public:
    [[nodiscard]] ForgePromptResult Request(const ForgePrompt& prompt) override;
};

}  // namespace Spark
