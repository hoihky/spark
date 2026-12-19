#include <gtest/gtest.h>

#include "afire/core/SharedPtr.hpp"
#include "afire/scene/assets/AssetHandle.hpp"
#include "afire/scene/assets/AssetLoadEvents.hpp"
#include "afire/scene/assets/AssetLoadOutcome.hpp"
#include "afire/scene/core/EntityHandle.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/mesh/Mesh.hpp"
#include "afire/scene/serialization/SceneDocument.hpp"
#include "afire/scene/serialization/SceneSerializer.hpp"

TEST(StabilityApiTest, TryLoadMeshSurfacesSyncError) {
    Afire::GameWorld world{};
    constexpr const char* kMissing = "afire/test/stability_missing_mesh.obj";
    const Afire::AssetLoadOutcome<Afire::SharedPtr<Afire::Mesh>> loaded = world.Assets().TryLoadMesh(kMissing);
    EXPECT_FALSE(loaded.ok);
    EXPECT_FALSE(loaded.errorMessage.IsEmpty());
    EXPECT_FALSE(static_cast<bool>(loaded.value));
    const Afire::Utf8String viaGet =
            world.Assets().GetLoadError(kMissing, Afire::AssetLoadJobKind::MeshObj);
    EXPECT_FALSE(viaGet.IsEmpty());
}

TEST(StabilityApiTest, AssetHandleBecomesInertAfterExpireLifetime) {
    Afire::GameWorld world{};
    constexpr const char* kKey = "afire/test/stability_handle_cube";
    auto mesh = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String(kKey));
    *mesh = Afire::Mesh::CreateUnitCube();
    world.Assets().RegisterMesh(mesh, kKey);

    Afire::AssetHandle handle = world.Assets().HoldAsset(Afire::CachedAssetKind::Mesh, kKey);
    ASSERT_TRUE(handle);

    world.Assets().Cache().ExpireLifetime();
    EXPECT_FALSE(handle.IsValid());
    handle.Reset();
}

TEST(StabilityApiTest, EntityHandleResolvesUntilDestroyed) {
    Afire::GameWorld world{};
    Afire::GameObject* object = world.Entities().Create();
    ASSERT_NE(object, nullptr);
    const Afire::EntityHandle handle = object->GetHandle();
    EXPECT_EQ(world.TryResolve(handle), object);

    world.DestroyGameObjectImmediate(object);
    EXPECT_EQ(world.TryResolve(handle), nullptr);
}

TEST(StabilityApiTest, SceneApplyFailClosedRollsBackAndReportsError) {
    Afire::GameWorld world{};
    const std::size_t before = world.GetGameObjectCount();

    Afire::SceneDocument document{};
    Afire::EntityRecord entity{};
    entity.id = 42;
    entity.name = Afire::Utf8String("StabilityBadMesh");
    Afire::ComponentRecord meshComponent{};
    meshComponent.kind = Afire::Utf8String("mesh");
    meshComponent.payload = Afire::Utf8String("custom \"stability_no_such_asset.obj\" 1.000000 1.000000 1.000000");
    entity.components.PushBack(meshComponent);
    document.entities.PushBack(entity);

    Afire::Utf8String error{};
    Afire::SceneApplyContext applyCtx{};
    applyCtx.assetsRoot = ".";
    applyCtx.outError = &error;

    Afire::SceneDeserializer deserializer{};
    EXPECT_FALSE(deserializer.Apply(document, world, applyCtx));
    EXPECT_EQ(world.GetGameObjectCount(), before);
    EXPECT_FALSE(error.IsEmpty());
}
