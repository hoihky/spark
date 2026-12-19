#pragma once

#include "afire/core/Array.hpp"
#include "afire/core/SharedPtr.hpp"
#include "afire/core/UniquePtr.hpp"
#include "afire/core/Utf8String.hpp"
#include "afire/forge/ForgeDiagnostics.hpp"
#include "afire/forge/ForgeScene.hpp"
#include "afire/forge/providers/IForgePromptProvider.hpp"

namespace Afire {

class GameWorld;
class GameObject;

enum class ForgeBuildFlags : std::uint8_t {
    None = 0,
    Spawn = 1,
    PreferSkinned = 2,
};

struct ForgeBuildRequest {
    Utf8String script;
    ForgePrompt prompt{};
    bool usePrompt = false;
    Utf8String cacheKey{Utf8String("forge/generated")};
    Utf8String outputGlbPath;
    ForgeBuildFlags flags = ForgeBuildFlags::Spawn;
};

struct ForgeBuildResult {
    bool ok = false;
    Utf8String cacheKey;
    Utf8String glbPath;
    ForgeDiagnosticList diagnostics{};
    GameObject* spawned = nullptr;
};

/**
 * Async Forge modeling facade: provider → ForgeLang → evaluate → .glb → WorldAssets (+ optional spawn).
 */
class ForgeModelingSubsystem {
public:
    ForgeModelingSubsystem();

    void SetPromptProvider(UniquePtr<IForgePromptProvider> provider) noexcept;
    [[nodiscard]] IForgePromptProvider* GetPromptProvider() noexcept { return promptProvider.Get(); }

    /** Queue a build (script or prompt). Completed results are applied on <c>Pump</c>. */
    void RequestBuild(ForgeBuildRequest request);

    /** Synchronous compile path for tools/tests. */
    [[nodiscard]] ForgeBuildResult BuildFromScript(
            GameWorld& world,
            const char* script,
            const char* cacheKey,
            ForgeBuildFlags flags = ForgeBuildFlags::None);

    [[nodiscard]] ForgeBuildResult BuildFromPrompt(
            GameWorld& world,
            const ForgePrompt& prompt,
            const char* cacheKey,
            ForgeBuildFlags flags = ForgeBuildFlags::None);

    /** Drain completed jobs: register assets and optionally spawn. */
    void Pump(GameWorld& world);

    [[nodiscard]] const Array<ForgeBuildResult>& GetCompletedResults() const noexcept { return completed; }
    void ClearCompleted() noexcept { completed.Clear(); }

private:
    [[nodiscard]] ForgeBuildResult ExecuteBuild(GameWorld& world, const ForgeBuildRequest& request);
    [[nodiscard]] GameObject* SpawnFromScene(GameWorld& world, const ForgeScene& scene, const char* cacheKey);

    UniquePtr<IForgePromptProvider> promptProvider;
    Array<ForgeBuildRequest> pending;
    Array<ForgeBuildResult> completed;
};

}  // namespace Afire
