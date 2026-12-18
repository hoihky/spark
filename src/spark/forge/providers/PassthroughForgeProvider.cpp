#include "spark/forge/providers/PassthroughForgeProvider.hpp"

namespace Spark {

ForgePromptResult PassthroughForgeProvider::Request(const ForgePrompt& prompt) {
    ForgePromptResult result{};
    result.ok = true;
    result.forgeScript = prompt.text;
    return result;
}

}  // namespace Spark
