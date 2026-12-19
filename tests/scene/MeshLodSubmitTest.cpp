#include <gtest/gtest.h>

#include "afire/core/Array.hpp"
#include "afire/core/SharedPtr.hpp"
#include "afire/core/Utf8String.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/ecs/components/rendering/MeshLodComponent.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/scene/lod/MeshLodLevel.hpp"
#include "afire/scene/lod/MeshLodSubmit.hpp"

TEST(MeshLodSubmitTest, RigidLodSelectsCustomMeshAtDistance) {
    Afire::MeshComponent mesh{Afire::SharedPtr<Afire::Mesh>{}, Afire::SceneMeshSlot::UnitCube, Afire::Vector3::One};
    auto lodMesh = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String{"LodMesh"});
    Afire::MeshLodComponent lod{};
    Afire::Array<Afire::MeshLodLevel> levels{};
    levels.PushBack(Afire::MeshLodLevel{.minDistance = 0.0F, .meshSlot = Afire::SceneMeshSlot::UnitCube});
    Afire::MeshLodLevel farLod{};
    farLod.minDistance = 50.0F;
    farLod.meshSlot = Afire::SceneMeshSlot::Custom;
    farLod.rigidMesh = lodMesh;
    farLod.paletteUpdateStride = 4U;
    levels.PushBack(farLod);
    lod.GetLevels() = levels;
    lod.SetHysteresisMeters(0.0F);

    const Afire::Matrix4 world = Afire::Matrix4::Translation({0.0F, 0.0F, 60.0F});
    const Afire::MeshLodResolvedDraw nearDraw =
            Afire::MeshLodResolveRigidDraw(mesh, &lod, {0.0F, 0.0F, 0.0F}, world);
    EXPECT_EQ(nearDraw.lodIndex, 1U);
    EXPECT_EQ(nearDraw.meshSlot, Afire::SceneMeshSlot::Custom);
    EXPECT_EQ(nearDraw.rigidMesh.Get(), lodMesh.Get());
    EXPECT_EQ(nearDraw.paletteUpdateStride, 4U);
}