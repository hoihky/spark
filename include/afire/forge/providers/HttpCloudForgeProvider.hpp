#pragma once

#include "afire/core/Utf8String.hpp"
#include "afire/forge/providers/IForgePromptProvider.hpp"

namespace Afire {

/**
 * Cloud chat completions → ForgeLang.
 * When no API endpoint/key is configured, falls back to a deterministic template script from the prompt text.
 */
class HttpCloudForgeProvider final : public IForgePromptProvider {
public:
    void SetEndpointUrl(Utf8String url) noexcept { endpointUrl = MoveTemp(url); }
    void SetApiKey(Utf8String key) noexcept { apiKey = MoveTemp(key); }
    void SetModel(Utf8String modelName) noexcept { model = MoveTemp(modelName); }

    [[nodiscard]] ForgePromptResult Request(const ForgePrompt& prompt) override;

private:
    Utf8String endpointUrl;
    Utf8String apiKey;
    Utf8String model{Utf8String("forge-agent")};
};

}  // namespace Afire
