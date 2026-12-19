#include <gtest/gtest.h>

#include "afire/config.hpp"
#include "afire/ecs/components/rendering/MaterialComponent.hpp"
#include "afire/ecs/components/rendering/MultiMaterialComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/material/MaterialAsset.hpp"
#include "afire/scene/material/MaterialAssetLoader.hpp"
#include "afire/scene/serialization/ComponentSnapshotRegistry.hpp"
#include "afire/scene/serialization/MaterialSlotSnapshot.hpp"
#include "afire/scene/serialization/IComponentSnapshotHandler.hpp"
#include "afire/scene/serialization/SceneSerializer.hpp"
#include "afire/scene/texture/Texture2D.hpp"

#include <cstdio>
#include <cstring>
#include <sys/stat.h>

namespace {

constexpr const char* kTestMaterialKey = "materials/test_roundtrip.afiremat";

Afire::Utf8String TestMaterialDiskPath() {
    Afire::Utf8String path(AFIRE_BUILD_ASSETS_DIR);
    path.AppendUtf8("/materials/test_roundtrip.afiremat");
    return path;
}

void PumpUntilMaterialReady(Afire::GameWorld& world, const char* key, const int maxFrames = 200) {
    for (int frame = 0; frame < maxFrames; ++frame) {
        world.Assets().Pump();
        if (world.Assets().IsMaterialReady(key)) {
            return;
        }
    }
}

}  // namespace

TEST(MaterialLibraryRoundTripTest, ResolveReadablePathFindsBuildAssetsMaterial) {
    const Afire::Utf8String diskPath = TestMaterialDiskPath();
    std::remove(diskPath.CStr());

    Afire::MaterialAsset asset{};
    asset.tint = {0.3F, 0.6F, 0.9F};
    asset.metallic = 0.42F;
    asset.roughness = 0.58F;
    ASSERT_TRUE(Afire::MaterialAssetLoader::TrySaveToFile(diskPath.CStr(), asset, AFIRE_BUILD_ASSETS_DIR));

    const Afire::Utf8String resolved = Afire::MaterialAssetLoader::ResolveReadablePath(kTestMaterialKey);
    EXPECT_STREQ(resolved.CStr(), diskPath.CStr());

    std::remove(diskPath.CStr());
}

TEST(MaterialLibraryRoundTripTest, AfireMatSlotV1ParsesSavedScalars) {
    const char* line =
            "\"\" \"\" \"\" \"\" 0.800000 0.200000 0.150000 0.330000 0.670000 1.000000 1.000000 1.000000 "
            "1.000000 0.500000 0.100000 2.500000 1.000000 1.000000 1.000000 0 1.000000 0.000000 0 ";
    const char* cursor = line;
    Afire::MaterialSlotSnapshot::Data slot{};
    ASSERT_TRUE(Afire::MaterialSlotSnapshot::TryParseSlotV1(cursor, slot));
    EXPECT_FLOAT_EQ(slot.tint.x, 0.8F);
    EXPECT_FLOAT_EQ(slot.metallic, 0.33F);
    EXPECT_FLOAT_EQ(slot.emissiveIntensity, 2.5F);
}

TEST(MaterialLibraryRoundTripTest, AfireMatPersistsToonScalars) {
    const Afire::Utf8String diskPath = TestMaterialDiskPath();
    std::remove(diskPath.CStr());

    Afire::MaterialAsset source{};
    source.shadingModel = Afire::SceneShadingModel::ToonCel;
    source.toonDiffuseBands = 5;
    source.toonRimIntensity = 0.8F;
    source.toonRimPower = 3.2F;
    source.tint = {0.4F, 0.5F, 0.6F};
    ASSERT_TRUE(Afire::MaterialAssetLoader::TrySaveToFile(diskPath.CStr(), source, AFIRE_BUILD_ASSETS_DIR));

    Afire::MaterialAssetFilePayload decoded{};
    ASSERT_TRUE(Afire::MaterialAssetLoader::TryDecodeFromFile(kTestMaterialKey, decoded));
    EXPECT_EQ(decoded.asset.shadingModel, Afire::SceneShadingModel::ToonCel);
    EXPECT_EQ(decoded.asset.toonDiffuseBands, 5);
    EXPECT_FLOAT_EQ(decoded.asset.toonRimIntensity, 0.8F);
    EXPECT_FLOAT_EQ(decoded.asset.toonRimPower, 3.2F);

    std::remove(diskPath.CStr());
}

TEST(MaterialLibraryRoundTripTest, AfireMatSaveLoadRoundTrip) {
    const Afire::Utf8String diskPath = TestMaterialDiskPath();
    std::remove(diskPath.CStr());

    Afire::GameWorld world{};
    Afire::MaterialAsset source{};
    source.name = Afire::Utf8String(kTestMaterialKey);
    source.tint = {0.8F, 0.2F, 0.15F};
    source.metallic = 0.33F;
    source.roughness = 0.67F;
    source.emissiveColor = {1.0F, 0.5F, 0.1F};
    source.emissiveIntensity = 2.5F;

    ASSERT_TRUE(world.Assets().SaveMaterialAsset(diskPath.CStr(), source, AFIRE_BUILD_ASSETS_DIR));

    Afire::MaterialAssetFilePayload decoded{};
    ASSERT_TRUE(Afire::MaterialAssetLoader::TryDecodeFromFile(kTestMaterialKey, decoded))
            << "decode failed for saved afiremat";

    const Afire::AssetLoadOutcome<Afire::MaterialAsset> loaded = world.Assets().TryLoadMaterial(kTestMaterialKey);
    ASSERT_TRUE(loaded.ok) << loaded.errorMessage.CStr();
    EXPECT_FLOAT_EQ(loaded.value.tint.x, source.tint.x);
    EXPECT_FLOAT_EQ(loaded.value.metallic, source.metallic);
    EXPECT_FLOAT_EQ(loaded.value.roughness, source.roughness);
    EXPECT_FLOAT_EQ(loaded.value.emissiveIntensity, source.emissiveIntensity);

    std::remove(diskPath.CStr());
}

TEST(MaterialLibraryRoundTripTest, MaterialComponentAssetAsyncApply) {
    const Afire::Utf8String diskPath = TestMaterialDiskPath();
    std::remove(diskPath.CStr());

    Afire::GameWorld world{};
    Afire::MaterialAsset source{};
    source.tint = {0.15F, 0.85F, 0.4F};
    source.metallic = 0.75F;
    source.roughness = 0.25F;
    ASSERT_TRUE(world.Assets().SaveMaterialAsset(diskPath.CStr(), source, AFIRE_BUILD_ASSETS_DIR));

    Afire::GameObject* object = world.CreateGameObject();
    Afire::MaterialComponent* material = object->AddComponent<Afire::MaterialComponent>();
    ASSERT_NE(material, nullptr);
    material->SetMaterialAsset(world, kTestMaterialKey);
    EXPECT_TRUE(material->HasMaterialAsset());
    EXPECT_FLOAT_EQ(material->GetMetallic(), 0.0F);

    PumpUntilMaterialReady(world, kTestMaterialKey);
    material->TryApplyMaterialAsset(world);

    EXPECT_TRUE(world.Assets().IsMaterialReady(kTestMaterialKey));
    EXPECT_FLOAT_EQ(material->GetTint().x, source.tint.x);
    EXPECT_FLOAT_EQ(material->GetMetallic(), source.metallic);
    EXPECT_FLOAT_EQ(material->GetRoughness(), source.roughness);

    material->ClearMaterialAsset(world);
    world.DestroyGameObject(object);
    std::remove(diskPath.CStr());
}

TEST(MaterialLibraryRoundTripTest, AsyncLoadResolvesCacheKeyTexture) {
    const Afire::Utf8String diskPath = TestMaterialDiskPath();
    std::remove(diskPath.CStr());

    Afire::GameWorld world{};
    constexpr const char* kTextureKey = "test/procedural_base";
    Afire::SharedPtr<Afire::Texture2D> texture =
            Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String(kTextureKey));
    *texture = Afire::Texture2D::CreateCheckerboard(
            8, 2, Afire::Vector3{1.0F, 0.0F, 0.0F}, Afire::Vector3{0.0F, 0.0F, 1.0F});
    world.Assets().RegisterTexture(texture, kTextureKey);

    Afire::MaterialAsset source{};
    source.baseColor = texture;
    source.tint = {0.9F, 0.8F, 0.7F};
    source.metallic = 0.5F;
    source.roughness = 0.4F;
    ASSERT_TRUE(world.Assets().SaveMaterialAsset(diskPath.CStr(), source, AFIRE_BUILD_ASSETS_DIR, &world.Assets().Cache()));

    Afire::MaterialAssetFilePayload decoded{};
    ASSERT_TRUE(Afire::MaterialAssetLoader::TryDecodeFromFile(kTestMaterialKey, decoded));
    EXPECT_FALSE(decoded.asset.baseColor);
    EXPECT_STREQ(decoded.slot.baseColorPath.CStr(), kTextureKey);

    world.Assets().RequestMaterial(kTestMaterialKey);
    PumpUntilMaterialReady(world, kTestMaterialKey);

    const Afire::MaterialAsset* loaded = world.Assets().TryGetMaterialByKeyOrPath(kTestMaterialKey);
    ASSERT_NE(loaded, nullptr);
    ASSERT_TRUE(loaded->baseColor);
    EXPECT_EQ(loaded->baseColor.Get(), texture.Get());
    EXPECT_FLOAT_EQ(loaded->tint.x, source.tint.x);
    EXPECT_FLOAT_EQ(loaded->metallic, source.metallic);

    std::remove(diskPath.CStr());
}

TEST(MaterialLibraryRoundTripTest, AsyncLoadResolvesTextureDisplayNameAlias) {
    const Afire::Utf8String diskPath = TestMaterialDiskPath();
    std::remove(diskPath.CStr());

    Afire::GameWorld world{};
    constexpr const char* kTextureKey = "afire/demo/display_alias";
    constexpr const char* kDisplayName = "KenneyBricks";
    Afire::SharedPtr<Afire::Texture2D> texture =
            Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String(kDisplayName));
    *texture = Afire::Texture2D::CreateCheckerboard(
            8, 2, Afire::Vector3{1.0F, 0.0F, 0.0F}, Afire::Vector3{0.0F, 0.0F, 1.0F});
    world.Assets().RegisterTexture(texture, kTextureKey);

    Afire::MaterialAsset source{};
    source.baseColor = texture;
    source.tint = {0.4F, 0.5F, 0.6F};
    ASSERT_TRUE(world.Assets().SaveMaterialAsset(diskPath.CStr(), source, AFIRE_BUILD_ASSETS_DIR));

    world.Assets().ReleaseAsset(Afire::CachedAssetKind::Material, kTestMaterialKey);
    world.Assets().InvalidateLoadState(kTestMaterialKey, Afire::AssetLoadJobKind::Material);
    world.Assets().RequestMaterial(kTestMaterialKey);
    PumpUntilMaterialReady(world, kTestMaterialKey);

    const Afire::MaterialAsset* loaded = world.Assets().TryGetMaterialByKeyOrPath(kTestMaterialKey);
    ASSERT_NE(loaded, nullptr);
    ASSERT_TRUE(loaded->baseColor);
    EXPECT_EQ(loaded->baseColor.Get(), texture.Get());

    std::remove(diskPath.CStr());
}

TEST(MaterialLibraryRoundTripTest, SceneMaterialV4RoundTrip) {
    const Afire::Utf8String diskPath = TestMaterialDiskPath();
    std::remove(diskPath.CStr());

    Afire::GameWorld sourceWorld{};
    Afire::MaterialAsset sourceAsset{};
    sourceAsset.tint = {0.55F, 0.35F, 0.95F};
    sourceAsset.metallic = 0.18F;
    sourceAsset.roughness = 0.82F;
    ASSERT_TRUE(sourceWorld.Assets().SaveMaterialAsset(diskPath.CStr(), sourceAsset, AFIRE_BUILD_ASSETS_DIR));
    sourceWorld.Assets().RegisterMaterial(sourceAsset, kTestMaterialKey);

    Afire::GameObject* sourceObject = sourceWorld.CreateGameObject();
    sourceObject->GetName() = Afire::Utf8String("MaterialRoundTripSource");
    Afire::MaterialComponent* sourceMaterial = sourceObject->AddComponent<Afire::MaterialComponent>();
    sourceMaterial->SetMaterialAsset(sourceWorld, kTestMaterialKey);
    sourceMaterial->SetTint({0.9F, 0.1F, 0.1F});

    Afire::SceneCaptureContext captureCtx{};
    Afire::ComponentRecord captured{};
    const Afire::IComponentSnapshotHandler* handler =
            Afire::ComponentSnapshotRegistry::Default().Find(Afire::ComponentKind::Material);
    ASSERT_NE(handler, nullptr);
    ASSERT_TRUE(handler->TryCapture(*sourceObject, captureCtx, captured));
    EXPECT_TRUE(std::strncmp(captured.payload.CStr(), "v4 \"", 4) == 0);

    Afire::GameWorld restoreWorld{};
    Afire::GameObject* restoreObject = restoreWorld.CreateGameObject();
    Afire::SceneApplyContext applyCtx{};
    applyCtx.assetsRoot = AFIRE_BUILD_ASSETS_DIR;
    applyCtx.assetLoader = &restoreWorld.Assets().Loader();
    ASSERT_TRUE(handler->TryRestore(*restoreObject, captured, restoreWorld, applyCtx));

    Afire::MaterialComponent* restored = restoreObject->GetComponent<Afire::MaterialComponent>();
    ASSERT_NE(restored, nullptr);
    EXPECT_STREQ(restored->GetMaterialAssetKey().CStr(), kTestMaterialKey);
    EXPECT_FLOAT_EQ(restored->GetTint().x, 0.9F);

    PumpUntilMaterialReady(restoreWorld, kTestMaterialKey);
    restored->TryApplyMaterialAsset(restoreWorld);
    EXPECT_FLOAT_EQ(restored->GetMetallic(), sourceAsset.metallic);

    restored->ClearMaterialAsset(restoreWorld);
    sourceMaterial->ClearMaterialAsset(sourceWorld);
    restoreWorld.DestroyGameObject(restoreObject);
    sourceWorld.DestroyGameObject(sourceObject);
    std::remove(diskPath.CStr());
}

TEST(MaterialLibraryRoundTripTest, MultiMaterialV2RoundTrip) {
    const Afire::Utf8String diskPath = TestMaterialDiskPath();
    std::remove(diskPath.CStr());

    Afire::GameWorld sourceWorld{};
    Afire::MaterialAsset sourceAsset{};
    sourceAsset.tint = {0.2F, 0.7F, 0.3F};
    sourceAsset.metallic = 0.55F;
    sourceAsset.roughness = 0.35F;
    sourceAsset.shadingModel = Afire::SceneShadingModel::ToonCel;
    sourceAsset.toonDiffuseBands = 4;
    sourceAsset.toonRimIntensity = 0.6F;
    sourceAsset.toonRimPower = 2.5F;
    ASSERT_TRUE(sourceWorld.Assets().SaveMaterialAsset(diskPath.CStr(), sourceAsset, AFIRE_BUILD_ASSETS_DIR));
    sourceWorld.Assets().RegisterMaterial(sourceAsset, kTestMaterialKey);

    Afire::GameObject* sourceObject = sourceWorld.CreateGameObject();
    Afire::MultiMaterialComponent* sourceMulti = sourceObject->AddComponent<Afire::MultiMaterialComponent>();
    sourceMulti->ResizeSlots(2);
    sourceMulti->SetSlotMaterialAsset(sourceWorld, 0, kTestMaterialKey);
    sourceMulti->GetSlot(0).tint = {0.95F, 0.05F, 0.05F};
    sourceMulti->GetSlot(1).tint = {0.1F, 0.2F, 0.3F};
    sourceMulti->GetSlot(1).toonDiffuseBands = 2;
    sourceMulti->GetSlot(1).toonRimIntensity = 0.15F;
    sourceMulti->GetSlot(1).toonRimPower = 6.0F;

    Afire::SceneCaptureContext captureCtx{};
    Afire::ComponentRecord captured{};
    const Afire::IComponentSnapshotHandler* handler =
            Afire::ComponentSnapshotRegistry::Default().Find(Afire::ComponentKind::MultiMaterial);
    ASSERT_NE(handler, nullptr);
    ASSERT_TRUE(handler->TryCapture(*sourceObject, captureCtx, captured));
    EXPECT_TRUE(std::strncmp(captured.payload.CStr(), "v2 ", 3) == 0);

    Afire::GameWorld restoreWorld{};
    Afire::GameObject* restoreObject = restoreWorld.CreateGameObject();
    Afire::SceneApplyContext applyCtx{};
    applyCtx.assetsRoot = AFIRE_BUILD_ASSETS_DIR;
    applyCtx.assetLoader = &restoreWorld.Assets().Loader();
    ASSERT_TRUE(handler->TryRestore(*restoreObject, captured, restoreWorld, applyCtx));

    Afire::MultiMaterialComponent* restored = restoreObject->GetComponent<Afire::MultiMaterialComponent>();
    ASSERT_NE(restored, nullptr);
    EXPECT_EQ(restored->GetSlotCount(), 2U);
    EXPECT_STREQ(restored->GetSlotMaterialAssetKey(0).CStr(), kTestMaterialKey);
    EXPECT_FALSE(restored->SlotHasMaterialAsset(1));
    EXPECT_EQ(restored->GetSlot(1).toonDiffuseBands, 2);
    EXPECT_FLOAT_EQ(restored->GetSlot(1).toonRimPower, 6.0F);
    EXPECT_FLOAT_EQ(restored->GetSlot(0).tint.x, 0.95F);
    EXPECT_FLOAT_EQ(restored->GetSlot(0).toonRimIntensity, 0.6F);

    PumpUntilMaterialReady(restoreWorld, kTestMaterialKey);
    restored->TryApplyMaterialAssets(restoreWorld);
    EXPECT_FLOAT_EQ(restored->GetSlot(0).metallic, sourceAsset.metallic);

    restored->ClearAllMaterialAssets(restoreWorld);
    sourceMulti->ClearAllMaterialAssets(sourceWorld);
    restoreWorld.DestroyGameObject(restoreObject);
    sourceWorld.DestroyGameObject(sourceObject);
    std::remove(diskPath.CStr());
}

TEST(MaterialLibraryRoundTripTest, GltfMaterialLibraryKeyFormat) {
    const Afire::Utf8String key =
            Afire::MaterialAssetLoader::MakeGltfMaterialLibraryKey("models/hero.glb", 2);
    EXPECT_STREQ(key.CStr(), "models/hero.glb#material/2");
}

TEST(MaterialLibraryRoundTripTest, LoadGltfRegistersMaterialLibraryKeys) {
    Afire::Utf8String gltfPath(AFIRE_ASSETS_DIR);
    gltfPath.AppendUtf8("/models/DamagedHelmet.glb");
    struct stat st {};
    if (stat(gltfPath.CStr(), &st) != 0 || !S_ISREG(st.st_mode)) {
        GTEST_SKIP() << "DamagedHelmet.glb not available";
    }

    Afire::GameWorld world{};
    (void)world.Assets().LoadGltf(gltfPath.CStr());
    const Afire::Utf8String materialKey =
            Afire::MaterialAssetLoader::MakeGltfMaterialLibraryKey(gltfPath.CStr(), 0);
    const Afire::MaterialAsset* material = world.Assets().TryGetMaterialByKeyOrPath(materialKey.CStr());
    ASSERT_NE(material, nullptr);
    EXPECT_TRUE(material->HasAnyTexture());
}
