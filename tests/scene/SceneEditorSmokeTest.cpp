#include <gtest/gtest.h>

#include "afire/config.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/rendering/MaterialComponent.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/ecs/components/rendering/SkinnedMeshComponent.hpp"
#include "afire/ecs/components/world/SpawnPointComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/math/Quaternion.hpp"
#include "afire/scene/assets/ScenePathResolver.hpp"
#include "afire/scene/core/load/SceneInstanceTracker.hpp"
#include "afire/scene/core/load/SceneLoadSession.hpp"
#include "afire/scene/core/load/SceneManager.hpp"
#include "afire/scene/core/spawn/SpawnPointService.hpp"
#include "afire/scene/editor/SceneEditorContentModel.hpp"
#include "afire/scene/mesh/Mesh.hpp"
#include "afire/scene/prefab/PrefabCatalog.hpp"
#include "afire/scene/prefab/PrefabInstantiator.hpp"
#include "afire/scene/serialization/SceneDocument.hpp"
#include "afire/scene/serialization/ComponentSnapshotRegistry.hpp"
#include "afire/scene/serialization/IComponentSnapshotHandler.hpp"
#include "afire/scene/serialization/SceneSerializer.hpp"

#include <cstdio>
#include <cstring>
#include <sys/stat.h>

namespace {

constexpr const char* kSmokeSceneFile = "editor_smoke.afirescene";

Afire::Utf8String SmokeScenePath() {
    return Afire::ScenePathResolver::BuildRuntimePath("scenes", kSmokeSceneFile);
}

Afire::GameObject* FindByName(Afire::GameWorld& world, const char* name) {
    Afire::GameObject* found = nullptr;
    world.Entities().ForEach([&](Afire::GameObject* object) {
        if (object != nullptr && object->GetName() == Afire::Utf8String(name)) {
            found = object;
        }
    });
    return found;
}

std::size_t CountRenderableComponentsInSubtree(const Afire::GameObject& root) {
    std::size_t count = 0U;
    if (root.GetComponent<Afire::MeshComponent>() != nullptr || root.GetComponent<Afire::SkinnedMeshComponent>() != nullptr) {
        ++count;
    }
    const Afire::Array<Afire::GameObject*>& children = root.GetChildren();
    for (std::size_t i = 0; i < children.GetSize(); ++i) {
        if (children[i] != nullptr) {
            count += CountRenderableComponentsInSubtree(*children[i]);
        }
    }
    return count;
}

std::size_t CountSubtreeObjects(const Afire::GameObject& root) {
    std::size_t count = 1U;
    const Afire::Array<Afire::GameObject*>& children = root.GetChildren();
    for (std::size_t i = 0; i < children.GetSize(); ++i) {
        if (children[i] != nullptr) {
            count += CountSubtreeObjects(*children[i]);
        }
    }
    return count;
}

Afire::MaterialComponent* FindFirstMaterialDescendant(Afire::GameObject& root) {
    Afire::MaterialComponent* found = root.GetComponent<Afire::MaterialComponent>();
    if (found != nullptr) {
        return found;
    }
    const Afire::Array<Afire::GameObject*>& children = root.GetChildren();
    for (std::size_t i = 0; i < children.GetSize(); ++i) {
        if (children[i] == nullptr) {
            continue;
        }
        if (Afire::MaterialComponent* material = FindFirstMaterialDescendant(*children[i])) {
            return material;
        }
    }
    return nullptr;
}

/** Mirrors the editor's save/load/play scene pipeline without GLFW UI. */
class EditorSmokeHarness {
public:
    Afire::GameWorld world{};
    Afire::SceneManager sceneManager{world};
    Afire::SceneLoadSession loadSession{sceneManager};
    Afire::SceneEditorContentModel contentModel{};
    Afire::SceneInstanceTracker instanceTracker{};
    Afire::SharedPtr<Afire::Mesh> unitCubeAsset{};
    Afire::SceneInstanceId loadedSceneId = Afire::kInvalidSceneInstanceId;
    Afire::SceneDocument pendingLoadDocument{};
    bool sceneLoadInProgress = false;

    void SetupUnitCube() {
        unitCubeAsset = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("SmokeUnitCube"));
        *unitCubeAsset = Afire::Mesh::CreateUnitCube();
        world.Assets().RegisterMesh(unitCubeAsset, "afire/scene_editor/unit_cube");
    }

    void UnloadEditorSceneContent() {
        instanceTracker.UnloadAll(sceneManager);
        instanceTracker.Clear();
        loadedSceneId = Afire::kInvalidSceneInstanceId;
        sceneLoadInProgress = false;
        pendingLoadDocument = Afire::SceneDocument{};
        contentModel.ClearManualObjects(world);
        contentModel.ClearLists();
    }

    bool LoadSceneFile(const char* fileName) {
        const Afire::Utf8String path = Afire::ScenePathResolver::BuildRuntimePath("scenes", fileName);
        if (!Afire::ScenePathResolver::FileExists(path.CStr())) {
            return false;
        }
        Afire::SceneDeserializer deserializer{};
        Afire::SceneDocument document{};
        if (!deserializer.ReadFromFile(path.CStr(), document)) {
            return false;
        }
        UnloadEditorSceneContent();
        pendingLoadDocument = document;
        Afire::SceneLoadOptions options{};
        options.assetsRoot = Afire::ScenePathResolver::AssetsRoot();
        options.additive = true;
        loadedSceneId = sceneManager.BeginLoadSceneAsync(document, path.CStr(), options);
        if (loadedSceneId == Afire::kInvalidSceneInstanceId) {
            pendingLoadDocument = Afire::SceneDocument{};
            return false;
        }
        sceneLoadInProgress = true;
        return PumpUntilReady();
    }

    bool PumpUntilReady() {
        constexpr int kMaxIterations = 100000;
        for (int i = 0; i < kMaxIterations; ++i) {
            sceneManager.Pump();
            if (!sceneLoadInProgress || loadedSceneId == Afire::kInvalidSceneInstanceId) {
                return true;
            }
            if (sceneManager.IsSceneReady(loadedSceneId)) {
                FinalizeAsyncSceneLoad();
                sceneLoadInProgress = false;
                return true;
            }
            if (sceneManager.HasSceneFailed(loadedSceneId)) {
                sceneManager.UnloadScene(loadedSceneId);
                loadedSceneId = Afire::kInvalidSceneInstanceId;
                sceneLoadInProgress = false;
                pendingLoadDocument = Afire::SceneDocument{};
                return false;
            }
        }
        return false;
    }

    void FinalizeAsyncSceneLoad() {
        if (loadedSceneId == Afire::kInvalidSceneInstanceId) {
            return;
        }
        Afire::SceneEditorContentBindingHooks hooks{};
        hooks.unitCubeAsset = &unitCubeAsset;
        contentModel.IntegrateLoadedInstance(world, loadedSceneId, pendingLoadDocument, hooks);
        instanceTracker.Register(loadedSceneId);
        pendingLoadDocument = Afire::SceneDocument{};
    }

    bool PlaceUnitCube(const Afire::Vector3& position) {
        Afire::GameObject* object = world.CreateGameObject();
        object->GetName() = Afire::Utf8String("PlacedCube");
        Afire::TransformComponent* transform = object->AddComponent<Afire::TransformComponent>();
        transform->SetTranslation(position);
        object->AddComponent<Afire::MeshComponent>(
                unitCubeAsset, Afire::SceneMeshSlot::UnitCube, Afire::Vector3{0.55F, 0.35F, 0.22F});
        contentModel.TrackRoot(object);
        contentModel.TrackPlaced(object, Afire::Utf8String("builtin:unit_cube"));
        return true;
    }

    bool PlaceCratePrefab(const Afire::Vector3& position) {
        const Afire::Utf8String path = Afire::ScenePathResolver::BuildRuntimePath("prefabs", "crate.afirescene");
        Afire::PrefabInstantiateOptions options{};
        options.assetsRoot = Afire::ScenePathResolver::AssetsRoot();
        options.position = position;
        options.additive = true;
        options.pumpUntilReady = true;
        const Afire::PrefabInstantiateResult result = sceneManager.InstantiatePrefab(path.CStr(), options);
        if (!result.ready || result.rootObjects.IsEmpty()) {
            return false;
        }
        instanceTracker.Register(result.instanceId);
        for (std::size_t i = 0; i < result.rootObjects.GetSize(); ++i) {
            Afire::GameObject* root = result.rootObjects[i];
            if (root == nullptr) {
                continue;
            }
            contentModel.TrackRoot(root);
            contentModel.TrackPlaced(root, Afire::Utf8String("prefabs/crate.afirescene"));
        }
        return true;
    }

    bool PlaceGltfPrefab(const char* prefabFileName, const Afire::Vector3& position) {
        const Afire::Utf8String path = Afire::ScenePathResolver::BuildRuntimePath("prefabs", prefabFileName);
        Afire::PrefabInstantiateOptions options{};
        options.assetsRoot = Afire::ScenePathResolver::AssetsRoot();
        options.position = position;
        options.additive = true;
        options.pumpUntilReady = true;
        const Afire::PrefabInstantiateResult result = sceneManager.InstantiatePrefab(path.CStr(), options);
        if (!result.ready || result.rootObjects.IsEmpty()) {
            return false;
        }
        instanceTracker.Register(result.instanceId);
        Afire::Utf8String relativePath = Afire::Utf8String("prefabs/");
        relativePath.AppendUtf8(prefabFileName);
        for (std::size_t i = 0; i < result.rootObjects.GetSize(); ++i) {
            Afire::GameObject* root = result.rootObjects[i];
            if (root == nullptr) {
                continue;
            }
            contentModel.TrackRoot(root);
            contentModel.TrackPlaced(root, relativePath);
        }
        return true;
    }

    [[nodiscard]] std::size_t SaveTrackedScene(const char* fileName) const {
        Afire::SceneSerializer serializer{};
        Afire::SceneCaptureContext captureCtx = contentModel.BuildCaptureContext();
        const auto includeEntity = [this](const Afire::GameObject* object) -> bool {
            return contentModel.ShouldCapture(object);
        };
        Afire::SceneDocument document = serializer.Capture(world, captureCtx, includeEntity);
        document.header.name = Afire::Utf8String("EditorSmoke");
        document.header.assetsRoot = Afire::Utf8String(Afire::ScenePathResolver::AssetsRoot());
        const Afire::Utf8String path = Afire::ScenePathResolver::BuildRuntimePath("scenes", fileName);
        EXPECT_TRUE(serializer.WriteToFile(document, path.CStr()));
        return document.entities.GetSize();
    }

    void ReloadLikePlayMode(const char* fileName) {
        UnloadEditorSceneContent();
        ASSERT_TRUE(LoadSceneFile(fileName));
    }
};

bool FileContains(const char* path, const char* needle) {
    if (path == nullptr || needle == nullptr) {
        return false;
    }
    std::FILE* file = std::fopen(path, "rb");
    if (file == nullptr) {
        return false;
    }
    Afire::Array<char> buffer{};
    std::fseek(file, 0, SEEK_END);
    const long size = std::ftell(file);
    std::fseek(file, 0, SEEK_SET);
    if (size <= 0) {
        std::fclose(file);
        return false;
    }
    buffer.Resize(static_cast<std::size_t>(size) + 1U);
    const std::size_t readBytes = std::fread(buffer.GetData(), 1, static_cast<std::size_t>(size), file);
    std::fclose(file);
    buffer[readBytes] = '\0';
    return std::strstr(buffer.GetData(), needle) != nullptr;
}

}  // namespace

TEST(SceneEditorSmokeTest, ArenaLoadPlacePrefabSaveReloadRoundTrip) {
    const Afire::Utf8String arenaPath = Afire::ScenePathResolver::BuildRuntimePath("scenes", "arena.afirescene");
    struct stat arenaStat {};
    if (stat(arenaPath.CStr(), &arenaStat) != 0 || !S_ISREG(arenaStat.st_mode)) {
        GTEST_SKIP() << "arena.afirescene not available in build assets";
    }

    std::remove(SmokeScenePath().CStr());

    EditorSmokeHarness harness{};
    harness.SetupUnitCube();
    ASSERT_TRUE(harness.LoadSceneFile("arena.afirescene"));

    EXPECT_NE(FindByName(harness.world, "PlayerSpawn"), nullptr);
    EXPECT_NE(FindByName(harness.world, "CrateA"), nullptr);
    EXPECT_EQ(harness.contentModel.GetPlacedObjects().GetSize(), 4U);
    EXPECT_EQ(harness.contentModel.GetUserLights().GetSize(), 1U);

    ASSERT_TRUE(harness.PlaceUnitCube({3.0F, 0.425F, 2.0F}));
    EXPECT_EQ(harness.contentModel.GetPlacedObjects().GetSize(), 5U);
    EXPECT_NE(FindByName(harness.world, "PlacedCube"), nullptr);

    const std::size_t savedEntities = harness.SaveTrackedScene(kSmokeSceneFile);
    EXPECT_EQ(savedEntities, 6U);
    EXPECT_TRUE(FileContains(SmokeScenePath().CStr(), "spawn_point"));
    EXPECT_TRUE(FileContains(SmokeScenePath().CStr(), "point_light"));
    EXPECT_TRUE(FileContains(SmokeScenePath().CStr(), "mesh unit_cube"));

    harness.ReloadLikePlayMode(kSmokeSceneFile);
    EXPECT_EQ(harness.contentModel.GetPlacedObjects().GetSize(), 5U);
    EXPECT_EQ(harness.contentModel.GetUserLights().GetSize(), 1U);

    Afire::SpawnPointService spawnPoints{};
    const Afire::SceneSpawnPose spawn = spawnPoints.Resolve(harness.world, "Player");
    EXPECT_TRUE(spawn.found);
    EXPECT_NE(spawn.object, nullptr);
    EXPECT_STREQ(spawn.component->GetSpawnName().CStr(), "Player");

    const Afire::GameObject* placedCube = FindByName(harness.world, "PlacedCube");
    ASSERT_NE(placedCube, nullptr);
    const Afire::MeshComponent* mesh = placedCube->GetComponent<Afire::MeshComponent>();
    ASSERT_NE(mesh, nullptr);
    EXPECT_FLOAT_EQ(mesh->GetAlbedo().x, 0.55F);

    std::remove(SmokeScenePath().CStr());
}

TEST(SceneEditorSmokeTest, PlayModeReloadPreservesEditorScene) {
    const Afire::Utf8String arenaPath = Afire::ScenePathResolver::BuildRuntimePath("scenes", "arena.afirescene");
    struct stat arenaStat {};
    if (stat(arenaPath.CStr(), &arenaStat) != 0 || !S_ISREG(arenaStat.st_mode)) {
        GTEST_SKIP() << "arena.afirescene not available in build assets";
    }

    std::remove(SmokeScenePath().CStr());

    EditorSmokeHarness harness{};
    harness.SetupUnitCube();
    ASSERT_TRUE(harness.LoadSceneFile("arena.afirescene"));
    ASSERT_TRUE(harness.PlaceUnitCube({1.5F, 0.425F, -1.0F}));
    const std::size_t savedEntities = harness.SaveTrackedScene(kSmokeSceneFile);
    ASSERT_EQ(savedEntities, 6U);

    const std::size_t placedBeforePlay = harness.contentModel.GetPlacedObjects().GetSize();
    const std::size_t lightsBeforePlay = harness.contentModel.GetUserLights().GetSize();

    (void)harness.SaveTrackedScene(kSmokeSceneFile);
    harness.ReloadLikePlayMode(kSmokeSceneFile);

    Afire::SpawnPointService spawnPoints{};
    EXPECT_TRUE(spawnPoints.Resolve(harness.world, "Player").found);
    EXPECT_EQ(harness.contentModel.GetPlacedObjects().GetSize(), placedBeforePlay);
    EXPECT_EQ(harness.contentModel.GetUserLights().GetSize(), lightsBeforePlay);

    harness.ReloadLikePlayMode(kSmokeSceneFile);
    EXPECT_EQ(harness.contentModel.GetPlacedObjects().GetSize(), placedBeforePlay);
    EXPECT_NE(FindByName(harness.world, "CrateA"), nullptr);
    EXPECT_NE(FindByName(harness.world, "PlacedCube"), nullptr);

    std::remove(SmokeScenePath().CStr());
}

TEST(SceneEditorSmokeTest, PrefabSaveReloadRoundTrip) {
    const Afire::Utf8String prefabPath = Afire::ScenePathResolver::BuildRuntimePath("prefabs", "crate.afirescene");
    struct stat prefabStat {};
    if (stat(prefabPath.CStr(), &prefabStat) != 0 || !S_ISREG(prefabStat.st_mode)) {
        GTEST_SKIP() << "crate.afirescene prefab not available";
    }

    std::remove(SmokeScenePath().CStr());

    EditorSmokeHarness harness{};
    harness.SetupUnitCube();
    ASSERT_TRUE(harness.LoadSceneFile("arena.afirescene"));
    ASSERT_TRUE(harness.PlaceCratePrefab({3.0F, 0.0F, 2.0F}));
    const std::size_t savedEntities = harness.SaveTrackedScene(kSmokeSceneFile);
    ASSERT_GE(savedEntities, 6U);
    EXPECT_TRUE(FileContains(SmokeScenePath().CStr(), "mesh unit_cube \"builtin:unit_cube\""));

    harness.ReloadLikePlayMode(kSmokeSceneFile);
    const Afire::GameObject* crate = FindByName(harness.world, "Crate");
    ASSERT_NE(crate, nullptr);
    const Afire::MeshComponent* mesh = crate->GetComponent<Afire::MeshComponent>();
    ASSERT_NE(mesh, nullptr);
    EXPECT_FLOAT_EQ(mesh->GetAlbedo().x, 0.72F);

    std::remove(SmokeScenePath().CStr());
}

TEST(SceneEditorSmokeTest, GltfPrefabSaveReloadDoesNotDuplicateMeshes) {
    const Afire::Utf8String prefabPath =
            Afire::ScenePathResolver::BuildRuntimePath("prefabs", "imported_DamagedHelmet.afirescene");
    struct stat prefabStat {};
    if (stat(prefabPath.CStr(), &prefabStat) != 0 || !S_ISREG(prefabStat.st_mode)) {
        GTEST_SKIP() << "imported_DamagedHelmet.afirescene prefab not available";
    }

    std::remove(SmokeScenePath().CStr());

    EditorSmokeHarness harness{};
    harness.SetupUnitCube();
    ASSERT_TRUE(harness.LoadSceneFile("arena.afirescene"));
    ASSERT_TRUE(harness.PlaceGltfPrefab("imported_DamagedHelmet.afirescene", {0.0F, 0.0F, 4.0F}));

    const Afire::GameObject* helmet = FindByName(harness.world, "DamagedHelmet");
    ASSERT_NE(helmet, nullptr);
    const std::size_t objectsBefore = CountSubtreeObjects(*helmet);
    const std::size_t renderablesBefore = CountRenderableComponentsInSubtree(*helmet);
    ASSERT_GT(objectsBefore, 1U);
    ASSERT_GT(renderablesBefore, 0U);

    const std::size_t savedEntities = harness.SaveTrackedScene(kSmokeSceneFile);
    EXPECT_EQ(savedEntities, 6U);
    EXPECT_TRUE(FileContains(SmokeScenePath().CStr(), "gltf_scene"));
    EXPECT_TRUE(FileContains(SmokeScenePath().CStr(), "v2 \""));
    EXPECT_FALSE(FileContains(SmokeScenePath().CStr(), "skinned_mesh"));

    harness.ReloadLikePlayMode(kSmokeSceneFile);

    const Afire::GameObject* helmetAfter = FindByName(harness.world, "DamagedHelmet");
    ASSERT_NE(helmetAfter, nullptr);
    EXPECT_EQ(CountSubtreeObjects(*helmetAfter), objectsBefore);
    EXPECT_EQ(CountRenderableComponentsInSubtree(*helmetAfter), renderablesBefore);

    std::remove(SmokeScenePath().CStr());
}

TEST(SceneEditorSmokeTest, GltfPrefabMaterialOverridesSurviveSaveReload) {
    const Afire::Utf8String prefabPath =
            Afire::ScenePathResolver::BuildRuntimePath("prefabs", "imported_DamagedHelmet.afirescene");
    struct stat prefabStat {};
    if (stat(prefabPath.CStr(), &prefabStat) != 0 || !S_ISREG(prefabStat.st_mode)) {
        GTEST_SKIP() << "imported_DamagedHelmet.afirescene prefab not available";
    }

    std::remove(SmokeScenePath().CStr());

    EditorSmokeHarness harness{};
    harness.SetupUnitCube();
    ASSERT_TRUE(harness.LoadSceneFile("arena.afirescene"));
    ASSERT_TRUE(harness.PlaceGltfPrefab("imported_DamagedHelmet.afirescene", {1.0F, 0.0F, 4.0F}));

    Afire::GameObject* helmet = FindByName(harness.world, "DamagedHelmet");
    ASSERT_NE(helmet, nullptr);
    Afire::MaterialComponent* editedMaterial = FindFirstMaterialDescendant(*helmet);
    ASSERT_NE(editedMaterial, nullptr);
    editedMaterial->SetMetallic(0.17F);
    editedMaterial->SetRoughness(0.83F);
    editedMaterial->SetEmissive({0.2F, 0.1F, 0.05F}, 2.5F);

    const std::size_t savedEntities = harness.SaveTrackedScene(kSmokeSceneFile);
    ASSERT_EQ(savedEntities, 6U);
    EXPECT_TRUE(FileContains(SmokeScenePath().CStr(), " mat "));

    harness.ReloadLikePlayMode(kSmokeSceneFile);

    const Afire::GameObject* helmetAfter = FindByName(harness.world, "DamagedHelmet");
    ASSERT_NE(helmetAfter, nullptr);
    const Afire::MaterialComponent* restoredMaterial =
            FindFirstMaterialDescendant(const_cast<Afire::GameObject&>(*helmetAfter));
    ASSERT_NE(restoredMaterial, nullptr);
    EXPECT_FLOAT_EQ(restoredMaterial->GetMetallic(), 0.17F);
    EXPECT_FLOAT_EQ(restoredMaterial->GetRoughness(), 0.83F);
    EXPECT_FLOAT_EQ(restoredMaterial->GetEmissiveIntensity(), 2.5F);

    std::remove(SmokeScenePath().CStr());
}

TEST(SceneEditorSmokeTest, LegacyPrefabMeshPathRestoresAsUnitCube) {
    Afire::GameWorld world{};
    Afire::GameObject* object = world.CreateGameObject();
    Afire::SceneApplyContext applyCtx{};
    applyCtx.assetsRoot = AFIRE_ASSETS_DIR;
    applyCtx.assetLoader = &world.Assets().Loader();

    Afire::ComponentRecord record{};
    record.kind = Afire::Utf8String("mesh");
    record.payload = Afire::Utf8String("unit_cube \"prefabs/barrel.afirescene\" 0.550000 0.350000 0.220000");

    const Afire::IComponentSnapshotHandler* handler =
            Afire::ComponentSnapshotRegistry::Default().Find(Afire::ComponentKind::Mesh);
    ASSERT_NE(handler, nullptr);
    ASSERT_TRUE(handler->TryRestore(*object, record, world, applyCtx));

    const Afire::MeshComponent* mesh = object->GetComponent<Afire::MeshComponent>();
    ASSERT_NE(mesh, nullptr);
    EXPECT_FLOAT_EQ(mesh->GetAlbedo().x, 0.55F);
    EXPECT_TRUE(mesh->GetMesh());
}

TEST(SceneEditorSmokeTest, PrefabInstantiateOnly) {
    const Afire::Utf8String prefabPath = Afire::ScenePathResolver::BuildRuntimePath("prefabs", "crate.afirescene");
    struct stat prefabStat {};
    if (stat(prefabPath.CStr(), &prefabStat) != 0 || !S_ISREG(prefabStat.st_mode)) {
        GTEST_SKIP() << "crate.afirescene prefab not available";
    }

    EditorSmokeHarness harness{};
    harness.SetupUnitCube();
    ASSERT_TRUE(harness.PlaceCratePrefab({2.0F, 0.0F, 1.0F}));
    EXPECT_NE(FindByName(harness.world, "Crate"), nullptr);
}
