#include <gtest/gtest.h>

#include <cmath>

#include "afire/core/Array.hpp"
#include "afire/core/SharedPtr.hpp"
#include "afire/core/Utf8String.hpp"
#include "afire/scene/mesh/SkinnedMesh.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/scene/submit/SceneDrawListSorter.hpp"

TEST(SceneDrawListSorterTest, StableSortOpaqueOrdersMeshSlots) {
    Afire::Array<Afire::SceneDrawItem> items;
    Afire::SceneDrawItem custom{};
    custom.mesh = Afire::SceneMeshSlot::Custom;
    Afire::SceneDrawItem ground{};
    ground.mesh = Afire::SceneMeshSlot::GroundPlane;
    Afire::SceneDrawItem cube{};
    cube.mesh = Afire::SceneMeshSlot::UnitCube;

    items.PushBack(custom);
    items.PushBack(ground);
    items.PushBack(cube);

    Afire::SceneDrawListSorter::StableSortOpaqueDraws(items);

    ASSERT_EQ(items.GetSize(), 3U);
    EXPECT_EQ(items[0].mesh, Afire::SceneMeshSlot::GroundPlane);
    EXPECT_EQ(items[1].mesh, Afire::SceneMeshSlot::UnitCube);
    EXPECT_EQ(items[2].mesh, Afire::SceneMeshSlot::Custom);
}

TEST(SceneDrawListSorterTest, PartitionSplitsOpaqueAndTransparent) {
    Afire::Array<Afire::SceneDrawItem> items;
    Afire::SceneDrawItem opaque{};
    opaque.mesh = Afire::SceneMeshSlot::UnitCube;
    opaque.opacity = 1.0F;
    Afire::SceneDrawItem transparent{};
    transparent.mesh = Afire::SceneMeshSlot::UnitCube;
    transparent.opacity = 0.5F;

    items.PushBack(opaque);
    items.PushBack(transparent);

    Afire::SceneRenderParams params{};
    Afire::SceneDrawListSorter::PartitionIntoSceneParams(items, params, {0.0F, 0.0F, 0.0F});

    EXPECT_EQ(params.draws.GetSize(), 1U);
    EXPECT_EQ(params.transparentDraws.GetSize(), 1U);
    EXPECT_FLOAT_EQ(params.draws[0].opacity, 1.0F);
    EXPECT_FLOAT_EQ(params.transparentDraws[0].opacity, 0.5F);
}

TEST(SceneDrawListSorterTest, TransparentSortsFartherFirstByModelTranslation) {
    Afire::Array<Afire::SceneDrawItem> items;
    Afire::SceneDrawItem nearItem{};
    nearItem.opacity = 0.4F;
    nearItem.model = Afire::Matrix4::Translation({0.0F, 0.0F, -2.0F});

    Afire::SceneDrawItem farItem{};
    farItem.opacity = 0.4F;
    farItem.model = Afire::Matrix4::Translation({0.0F, 0.0F, -20.0F});

    items.PushBack(nearItem);
    items.PushBack(farItem);

    Afire::SceneRenderParams params{};
    params.transparentSortMode = Afire::SceneTransparentSortMode::BackToFrontByDepth;
    const Afire::Vector3 camera{0.0F, 0.0F, 0.0F};
    Afire::SceneDrawListSorter::PartitionIntoSceneParams(items, params, camera);

    ASSERT_EQ(params.transparentDraws.GetSize(), 2U);
    const auto sqDist = [&camera](const Afire::SceneDrawItem& item) {
        const float dx = item.model.m[12] - camera.x;
        const float dy = item.model.m[13] - camera.y;
        const float dz = item.model.m[14] - camera.z;
        return dx * dx + dy * dy + dz * dz;
    };
    EXPECT_GT(sqDist(params.transparentDraws[0]), sqDist(params.transparentDraws[1]));
}

TEST(SceneDrawListSorterTest, StableSortSpritesBySortOrder) {
    Afire::Array<Afire::SceneSpriteDraw> sprites;
    Afire::SceneSpriteDraw back{};
    back.sortOrder = 0;
    Afire::SceneSpriteDraw front{};
    front.sortOrder = 10;

    sprites.PushBack(back);
    sprites.PushBack(front);

    Afire::SceneDrawListSorter::StableSortSprites(sprites, Afire::SceneSpriteSortMode::SortOrderOnly);

    ASSERT_EQ(sprites.GetSize(), 2U);
    EXPECT_EQ(sprites[0].sortOrder, 0);
    EXPECT_EQ(sprites[1].sortOrder, 10);
}

TEST(SceneDrawListSorterTest, StableSortSpritesUsesWorldYWhenConfigured) {
    Afire::Array<Afire::SceneSpriteDraw> sprites;
    Afire::SceneSpriteDraw low{};
    low.sortOrder = 0;
    low.sortWorldY = 1.0F;
    Afire::SceneSpriteDraw high{};
    high.sortOrder = 0;
    high.sortWorldY = 5.0F;

    sprites.PushBack(low);
    sprites.PushBack(high);

    Afire::SceneDrawListSorter::StableSortSprites(sprites, Afire::SceneSpriteSortMode::SortOrderThenWorldY);

    ASSERT_EQ(sprites.GetSize(), 2U);
    EXPECT_FLOAT_EQ(sprites[0].sortWorldY, 5.0F);
    EXPECT_FLOAT_EQ(sprites[1].sortWorldY, 1.0F);
}

TEST(SceneDrawListSorterTest, StableSortTilemapsByLayerAndWorldY) {
    Afire::Array<Afire::SceneTilemapDraw> draws;
    Afire::SceneTilemapDraw behind{};
    behind.sortingLayerOrder = 0;
    behind.sortOrderBase = 0;
    behind.sortWorldYAnchor = 0.0F;
    Afire::SceneTilemapDraw inFront{};
    inFront.sortingLayerOrder = 5;
    inFront.sortOrderBase = 0;
    inFront.sortWorldYAnchor = 0.0F;

    draws.PushBack(behind);
    draws.PushBack(inFront);

    Afire::SceneDrawListSorter::StableSortTilemaps(draws);

    ASSERT_EQ(draws.GetSize(), 2U);
    EXPECT_EQ(draws[0].sortingLayerOrder, 0);
    EXPECT_EQ(draws[1].sortingLayerOrder, 5);
}

namespace {

void MarkTestPalette(Afire::Array<Afire::Matrix4>& palette, const float marker) {
    palette.Resize(4);
    for (std::size_t ji = 0; ji < palette.GetSize(); ++ji) {
        palette[ji] = Afire::Matrix4::Identity;
        palette[ji].m[0] = marker;
    }
}

}  // namespace

TEST(SceneDrawListSorterTest, StableSortPreservesSkinnedJointPalettes) {
    Afire::Array<Afire::SceneDrawItem> draws;
    for (std::uint32_t si = 0; si < 59U; ++si) {
        Afire::SceneDrawItem item{};
        item.mesh = Afire::SceneMeshSlot::Custom;
        item.drawableSort.sortingLayerOrder = static_cast<std::int16_t>(si % 7);
        item.drawableSort.sortingOrder = static_cast<std::int16_t>(59 - si);
        item.submeshIndex = si;
        MarkTestPalette(item.jointPalette, 10.0F + static_cast<float>(si) * 0.001F);
        draws.PushBack(item);
    }
    Afire::SceneDrawItem fox{};
    fox.mesh = Afire::SceneMeshSlot::Custom;
    fox.drawableSort.sortingLayerOrder = 3;
    fox.drawableSort.sortingOrder = 0;
    fox.submeshIndex = 0;
    MarkTestPalette(fox.jointPalette, 99.0F);
    draws.PushBack(fox);

    Afire::SceneDrawListSorter::StableSortOpaqueDraws(draws);

    std::size_t brainStemDraws = 0;
    std::size_t foxDraws = 0;
    for (std::size_t di = 0; di < draws.GetSize(); ++di) {
        const Afire::SceneDrawItem& draw = draws[di];
        ASSERT_FALSE(draw.jointPalette.IsEmpty());
        if (std::fabs(draw.jointPalette[0].m[0] - 99.0F) < 1.0e-3F) {
            ++foxDraws;
            continue;
        }
        ++brainStemDraws;
        const float expected = 10.0F + static_cast<float>(draw.submeshIndex) * 0.001F;
        EXPECT_NEAR(draw.jointPalette[0].m[0], expected, 1.0e-4F);
    }
    EXPECT_EQ(brainStemDraws, 59U);
    EXPECT_EQ(foxDraws, 1U);
}

TEST(SceneDrawListSorterTest, ReplicateSkinnedJointPalettesPerInstance_RepairsClearedSubmeshPalettes) {
    Afire::Array<Afire::SceneDrawItem> draws;
    Afire::SharedPtr<Afire::SkinnedMesh> mesh = Afire::MakeShared<Afire::SkinnedMesh>(Afire::Utf8String("test_mesh"));
    Afire::Matrix4 model = Afire::Matrix4::Identity;
    model.m[12] = 1.0F;

    for (std::uint32_t si = 0; si < 59U; ++si) {
        Afire::SceneDrawItem item{};
        item.mesh = Afire::SceneMeshSlot::Custom;
        item.skinnedMesh = mesh;
        item.model = model;
        item.submeshIndex = si;
        MarkTestPalette(item.jointPalette, 42.0F);
        draws.PushBack(item);
    }

    Afire::SceneDrawItem fox{};
    fox.mesh = Afire::SceneMeshSlot::Custom;
    fox.skinnedMesh = Afire::MakeShared<Afire::SkinnedMesh>(Afire::Utf8String("fox"));
    MarkTestPalette(fox.jointPalette, 99.0F);
    draws.PushBack(fox);

    Afire::SceneDrawListSorter::StableSortOpaqueDraws(draws);

    for (std::size_t di = 0; di < draws.GetSize(); ++di) {
        if (draws[di].skinnedMesh.Get() != mesh.Get()) {
            continue;
        }
        if (di % 3U == 1U) {
            draws[di].jointPalette.Clear();
        }
    }

    Afire::SceneDrawListSorter::ReplicateSkinnedJointPalettesPerInstance(draws);

    for (std::size_t di = 0; di < draws.GetSize(); ++di) {
        const Afire::SceneDrawItem& draw = draws[di];
        if (draw.skinnedMesh.Get() != mesh.Get()) {
            continue;
        }
        ASSERT_FALSE(draw.jointPalette.IsEmpty());
        EXPECT_NEAR(draw.jointPalette[0].m[0], 42.0F, 1.0e-4F);
    }
}

TEST(SceneDrawListSorterTest, ArrayGrowthPreservesSkinnedJointPalettes) {
    Afire::Array<Afire::SceneDrawItem> draws;
    draws.Reserve(8);
    for (std::uint32_t si = 0; si < 64U; ++si) {
        Afire::SceneDrawItem item{};
        item.submeshIndex = si;
        MarkTestPalette(item.jointPalette, 20.0F + static_cast<float>(si));
        draws.PushBack(item);
    }

    for (std::size_t di = 0; di < draws.GetSize(); ++di) {
        ASSERT_FALSE(draws[di].jointPalette.IsEmpty());
        const float expected = 20.0F + static_cast<float>(draws[di].submeshIndex);
        EXPECT_NEAR(draws[di].jointPalette[0].m[0], expected, 1.0e-4F);
    }
}