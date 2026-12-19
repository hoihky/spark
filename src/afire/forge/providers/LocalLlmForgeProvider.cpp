#include "afire/forge/providers/LocalLlmForgeProvider.hpp"

namespace Afire {

ForgePromptResult LocalLlmForgeProvider::Request(const ForgePrompt& prompt) {
    (void)prompt;
    ForgePromptResult result{};
#if defined(AFIRE_ENABLE_FORGE_LOCAL_LLM)
    result.ok = false;
    result.diagnostics.Add(
            ForgeDiagCode::ProviderError,
            1,
            1,
            "LocalLlmForgeProvider: AFIRE_ENABLE_FORGE_LOCAL_LLM set but no local runtime linked");
#else
    result.ok = false;
    result.diagnostics.Add(
            ForgeDiagCode::ProviderError,
            1,
            1,
            "LocalLlmForgeProvider disabled (define AFIRE_ENABLE_FORGE_LOCAL_LLM to enable)");
#endif
    return result;
}

}  // namespace Afire
