#include "afire/forge/providers/HttpCloudForgeProvider.hpp"

#include <cstdio>
#include <cstring>

namespace Afire {
namespace {

[[nodiscard]] Utf8String MakeTemplateScript(const ForgePrompt& prompt) {
    // Deterministic offline fallback when no cloud endpoint is configured.
    // Produces a skinned capsule humanoid so 2B contract is exercisable without network.
    (void)prompt;
    return Utf8String(
            "torso = capsule(0.18, 0.7) | coat(\"skin\", color=(0.90, 0.74, 0.62), rough=0.55)\n"
            "head = capsule(0.12, 0.28) | move(0, 0.55, 0)\n"
            "body = torso | fuse(head)\n"
            "arm = humanoid()\n"
            "skinned = bind(body, arm, method=\"distance\", radius=0.35)\n"
            "idle = clip(\"Idle\", 30, {0: pose(arm, {}), 15: pose(arm, {Spine: (0, 8, 0)}), 30: pose(arm, {})})\n"
            "export_skinned(skinned, arm, clips=[idle], \"forge/cloud_fallback\")\n");
}

}  // namespace

ForgePromptResult HttpCloudForgeProvider::Request(const ForgePrompt& prompt) {
    ForgePromptResult result{};
    // Remote HTTP completion is not linked in-tree yet; always emit a deterministic ForgeLang
    // template so agent/cloud wiring can be tested offline. Endpoint/apiKey are reserved for
    // a future HTTPS chat-completions transport.
    (void)endpointUrl;
    (void)apiKey;
    (void)model;
    result.ok = true;
    result.forgeScript = MakeTemplateScript(prompt);
    return result;
}

}  // namespace Afire
