#include "spark/forge/ForgeModelingSubsystem.hpp"

#include "spark/ecs/components/animation/AnimatorComponent.hpp"
#include "spark/ecs/components/core/TransformComponent.hpp"
#include "spark/ecs/GameObject.hpp"
#include "spark/engine/SceneRenderParams.hpp"
#include "spark/forge/ForgeLang.hpp"
#include "spark/forge/providers/PassthroughForgeProvider.hpp"
#include "spark/scene/assets/gltf/GltfAssetBindings.hpp"
#include "spark/scene/core/GameWorld.hpp"

#include <cstdio>

namespace Spark {

ForgeModelingSubsystem::ForgeModelingSubsystem() {
    promptProvider = UniquePtr<IForgePromptProvider>(MakeUnique<PassthroughForgeProvider>().Release());
}

void ForgeModelingSubsystem::SetPromptProvider(UniquePtr<IForgePromptProvider> provider) noexcept {
    promptProvider.Reset(provider.Release());
}

void ForgeModelingSubsystem::RequestBuild(ForgeBuildRequest request) {
    pending.PushBack(MoveTemp(request));
}

GameObject* ForgeModelingSubsystem::SpawnFromScene(
        GameWorld& /*world*/, const ForgeScene& /*scene*/, const char* /*cacheKey*/) {
    return {};
}

ForgeBuildResult ForgeModelingSubsystem::ExecuteBuild(GameWorld& world, const ForgeBuildRequest& request) {
    ForgeBuildResult result{};
    result.cacheKey = request.cacheKey;

    Utf8String script = request.script;
    if (request.usePrompt) {
        if (!promptProvider) {
            result.diagnostics.Add(ForgeDiagCode::ProviderError, 1, 1, "No prompt provider");
            return result;
        }
        ForgePromptResult promptResult = promptProvider->Request(request.prompt);
        if (!promptResult.ok) {
            result.diagnostics = MoveTemp(promptResult.diagnostics);
            return result;
        }
        script = MoveTemp(promptResult.forgeScript);
    }

    char pathBuf[512]{};
    if (!request.outputGlbPath.IsEmpty()) {
        std::snprintf(pathBuf, sizeof(pathBuf), "%s", request.outputGlbPath.CStr());
    } else {
        std::snprintf(pathBuf, sizeof(pathBuf), "forge_build_%s.glb", request.cacheKey.CStr());
        for (char* p = pathBuf; *p != '\0'; ++p) {
            if (*p == '/' || *p == '\\') {
                *p = '_';
            }
        }
    }

    ForgeCompileResult compiled = ForgeCompileToGlb(script.CStr(), pathBuf);
    result.diagnostics = MoveTemp(compiled.diagnostics);
    if (!compiled.ok) {
        return result;
    }
    result.glbPath = Utf8String(pathBuf);

    if (compiled.scene.exportKind == ForgeExportKind::Skinned) {
        auto outcome = world.Assets().TryLoadSkinnedGltf(pathBuf);
        if (!outcome.ok) {
            result.diagnostics.Add(ForgeDiagCode::IoError, 1, 1, "TryLoadSkinnedGltf failed after Forge write");
            return result;
        }
        world.Assets().RegisterSkinnedGltf(outcome.value, request.cacheKey.CStr());
        if ((static_cast<std::uint8_t>(request.flags) & static_cast<std::uint8_t>(ForgeBuildFlags::Spawn)) != 0) {
            GameObject* go = world.CreateGameObject();
            go->AddComponent<TransformComponent>();
            GltfAssetBinder::BindSkinnedMesh(*go, outcome.value);
            if (go->GetComponent<AnimatorComponent>() == nullptr && outcome.value.skeleton) {
                go->AddComponent<AnimatorComponent>(outcome.value.skeleton, 0u, 1.0F);
            }
            result.spawned = go;
        }
    } else {
        auto outcome = world.Assets().TryLoadGltf(pathBuf);
        if (!outcome.ok) {
            result.diagnostics.Add(ForgeDiagCode::IoError, 1, 1, "TryLoadGltf failed after Forge write");
            return result;
        }
        world.Assets().RegisterGltf(outcome.value, request.cacheKey.CStr());
        if ((static_cast<std::uint8_t>(request.flags) & static_cast<std::uint8_t>(ForgeBuildFlags::Spawn)) != 0) {
            GameObject* go = world.CreateGameObject();
            go->AddComponent<TransformComponent>();
            GltfAssetBinder::BindRigidMesh(*go, outcome.value, SceneMeshSlot::Custom);
            result.spawned = go;
        }
    }

    result.ok = true;
    return result;
}

ForgeBuildResult ForgeModelingSubsystem::BuildFromScript(
        GameWorld& world,
        const char* script,
        const char* cacheKey,
        const ForgeBuildFlags flags) {
    ForgeBuildRequest req{};
    req.script = Utf8String(script != nullptr ? script : "");
    req.cacheKey = Utf8String(cacheKey != nullptr ? cacheKey : "forge/generated");
    req.flags = flags;
    req.usePrompt = false;
    return ExecuteBuild(world, req);
}

ForgeBuildResult ForgeModelingSubsystem::BuildFromPrompt(
        GameWorld& world,
        const ForgePrompt& prompt,
        const char* cacheKey,
        const ForgeBuildFlags flags) {
    ForgeBuildRequest req{};
    req.prompt = prompt;
    req.usePrompt = true;
    req.cacheKey = Utf8String(cacheKey != nullptr ? cacheKey : "forge/generated");
    req.flags = flags;
    return ExecuteBuild(world, req);
}

void ForgeModelingSubsystem::Pump(GameWorld& world) {
    for (std::size_t i = 0; i < pending.GetSize(); ++i) {
        completed.PushBack(ExecuteBuild(world, pending[i]));
    }
    pending.Clear();
}

}  // namespace Spark
