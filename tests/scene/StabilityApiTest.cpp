#include <gtest/gtest.h>

#include "spark/core/SharedPtr.hpp"
#include "spark/scene/assets/AssetHandle.hpp"
#include "spark/scene/assets/AssetLoadEvents.hpp"
#include "spark/scene/assets/AssetLoadOutcome.hpp"
#include "spark/scene/core/EntityHandle.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/mesh/Mesh.hpp"
#include "spark/scene/serialization/SceneDocument.hpp"
#include "spark/scene/serialization/SceneSerializer.hpp"

TEST(StabilityApiTest, TryLoadMeshSurfacesSyncError) {
    Spark::GameWorld world{};
    constexpr const char* kMissing = "spark/test/stability_missing_mesh.obj";
    const Spark::AssetLoadOutcome<Spark::SharedPtr<Spark::Mesh>> loaded = world.Assets().TryLoadMesh(kMissing);
    EXPECT_FALSE(loaded.ok);
    EXPECT_FALSE(loaded.errorMessage.IsEmpty());
    EXPECT_FALSE(static_cast<bool>(loaded.value));
    const Spark::Utf8String viaGet =
            world.Assets().GetLoadError(kMissing, Spark::AssetLoadJobKind::MeshObj);
    EXPECT_FALSE(viaGet.IsEmpty());
}

TEST(StabilityApiTest, AssetHandleBecomesInertAfterExpireLifetime) {
    Spark::GameWorld world{};
    constexpr const char* kKey = "spark/test/stability_handle_cube";
    auto mesh = Spark::MakeShared<Spark::Mesh>(Spark::Utf8String(kKey));
    *mesh = Spark::Mesh::CreateUnitCube();
    world.Assets().RegisterMesh(mesh, kKey);

    Spark::AssetHandle handle = world.Assets().HoldAsset(Spark::CachedAssetKind::Mesh, kKey);
    ASSERT_TRUE(handle);

    world.Assets().Cache().ExpireLifetime();
    EXPECT_FALSE(handle.IsValid());
    handle.Reset();
}

TEST(StabilityApiTest, EntityHandleResolvesUntilDestroyed) {
    Spark::GameWorld world{};
    Spark::GameObject* object = world.Entities().Create();
    ASSERT_NE(object, nullptr);
    const Spark::EntityHandle handle = object->GetHandle();
    EXPECT_EQ(world.TryResolve(handle), object);

    world.DestroyGameObjectImmediate(object);
    EXPECT_EQ(world.TryResolve(handle), nullptr);
}

TEST(StabilityApiTest, SceneApplyFailClosedRollsBackAndReportsError) {
    Spark::GameWorld world{};
    const std::size_t before = world.GetGameObjectCount();

    Spark::SceneDocument document{};
    Spark::EntityRecord entity{};
    entity.id = 42;
    entity.name = Spark::Utf8String("StabilityBadMesh");
    Spark::ComponentRecord meshComponent{};
    meshComponent.kind = Spark::Utf8String("mesh");
    meshComponent.payload = Spark::Utf8String("custom \"stability_no_such_asset.obj\" 1.000000 1.000000 1.000000");
    entity.components.PushBack(meshComponent);
    document.entities.PushBack(entity);

    Spark::Utf8String error{};
    Spark::SceneApplyContext applyCtx{};
    applyCtx.assetsRoot = ".";
    applyCtx.outError = &error;

    Spark::SceneDeserializer deserializer{};
    EXPECT_FALSE(deserializer.Apply(document, world, applyCtx));
    EXPECT_EQ(world.GetGameObjectCount(), before);
    EXPECT_FALSE(error.IsEmpty());
}
