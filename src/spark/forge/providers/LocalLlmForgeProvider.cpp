#include "spark/forge/providers/LocalLlmForgeProvider.hpp"

namespace Spark {

ForgePromptResult LocalLlmForgeProvider::Request(const ForgePrompt& prompt) {
    (void)prompt;
    ForgePromptResult result{};
#if defined(SPARK_ENABLE_FORGE_LOCAL_LLM)
    result.ok = false;
    result.diagnostics.Add(
            ForgeDiagCode::ProviderError,
            1,
            1,
            "LocalLlmForgeProvider: SPARK_ENABLE_FORGE_LOCAL_LLM set but no local runtime linked");
#else
    result.ok = false;
    result.diagnostics.Add(
            ForgeDiagCode::ProviderError,
            1,
            1,
            "LocalLlmForgeProvider disabled (define SPARK_ENABLE_FORGE_LOCAL_LLM to enable)");
#endif
    return result;
}

}  // namespace Spark
