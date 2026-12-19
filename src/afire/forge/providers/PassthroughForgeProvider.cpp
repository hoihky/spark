#include "afire/forge/providers/PassthroughForgeProvider.hpp"

namespace Afire {

ForgePromptResult PassthroughForgeProvider::Request(const ForgePrompt& prompt) {
    ForgePromptResult result{};
    result.ok = true;
    result.forgeScript = prompt.text;
    return result;
}

}  // namespace Afire
