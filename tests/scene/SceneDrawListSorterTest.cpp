#include <gtest/gtest.h>

#include <cmath>

#include "spark/core/Array.hpp"
#include "spark/core/SharedPtr.hpp"
#include "spark/core/Utf8String.hpp"
#include "spark/scene/mesh/SkinnedMesh.hpp"
#include "spark/engine/SceneRenderParams.hpp"
#include "spark/math/Matrix4.hpp"
#include "spark/math/Vector3.hpp"
#include "spark/scene/submit/SceneDrawListSorter.hpp"

TEST(SceneDrawListSorterTest, StableSortOpaqueOrdersMeshSlots) {
    Spark::Array<Spark::SceneDrawItem> items;
    Spark::SceneDrawItem custom{};
    custom.mesh = Spark::SceneMeshSlot::Custom;
    Spark::SceneDrawItem ground{};
    ground.mesh = Spark::SceneMeshSlot::GroundPlane;
    Spark::SceneDrawItem cube{};
    cube.mesh = Spark::SceneMeshSlot::UnitCube;

    items.PushBack(custom);
    items.PushBack(ground);
    items.PushBack(cube);

    Spark::SceneDrawListSorter::StableSortOpaqueDraws(items);

    ASSERT_EQ(items.GetSize(), 3U);
    EXPECT_EQ(items[0].mesh, Spark::SceneMeshSlot::GroundPlane);
    EXPECT_EQ(items[1].mesh, Spark::SceneMeshSlot::UnitCube);
    EXPECT_EQ(items[2].mesh, Spark::SceneMeshSlot::Custom);
}

TEST(SceneDrawListSorterTest, PartitionSplitsOpaqueAndTransparent) {
    Spark::Array<Spark::SceneDrawItem> items;
    Spark::SceneDrawItem opaque{};
    opaque.mesh = Spark::SceneMeshSlot::UnitCube;
    opaque.opacity = 1.0F;
    Spark::SceneDrawItem transparent{};
    transparent.mesh = Spark::SceneMeshSlot::UnitCube;
    transparent.opacity = 0.5F;

    items.PushBack(opaque);
    items.PushBack(transparent);

    Spark::SceneRenderParams params{};
    Spark::SceneDrawListSorter::PartitionIntoSceneParams(items, params, {0.0F, 0.0F, 0.0F});

    EXPECT_EQ(params.draws.GetSize(), 1U);
    EXPECT_EQ(params.transparentDraws.GetSize(), 1U);
    EXPECT_FLOAT_EQ(params.draws[0].opacity, 1.0F);
    EXPECT_FLOAT_EQ(params.transparentDraws[0].opacity, 0.5F);
}

TEST(SceneDrawListSorterTest, TransparentSortsFartherFirstByModelTranslation) {
    Spark::Array<Spark::SceneDrawItem> items;
    Spark::SceneDrawItem nearItem{};
    nearItem.opacity = 0.4F;
    nearItem.model = Spark::Matrix4::Translation({0.0F, 0.0F, -2.0F});

    Spark::SceneDrawItem farItem{};
    farItem.opacity = 0.4F;
    farItem.model = Spark::Matrix4::Translation({0.0F, 0.0F, -20.0F});

    items.PushBack(nearItem);
    items.PushBack(farItem);

    Spark::SceneRenderParams params{};
    params.transparentSortMode = Spark::SceneTransparentSortMode::BackToFrontByDepth;
    const Spark::Vector3 camera{0.0F, 0.0F, 0.0F};
    Spark::SceneDrawListSorter::PartitionIntoSceneParams(items, params, camera);

    ASSERT_EQ(params.transparentDraws.GetSize(), 2U);
    const auto sqDist = [&camera](const Spark::SceneDrawItem& item) {
        const float dx = item.model.m[12] - camera.x;
        const float dy = item.model.m[13] - camera.y;
        const float dz = item.model.m[14] - camera.z;
        return dx * dx + dy * dy + dz * dz;
    };
    EXPECT_GT(sqDist(params.transparentDraws[0]), sqDist(params.transparentDraws[1]));
}

TEST(SceneDrawListSorterTest, StableSortSpritesBySortOrder) {
    Spark::Array<Spark::SceneSpriteDraw> sprites;
    Spark::SceneSpriteDraw back{};
    back.sortOrder = 0;
    Spark::SceneSpriteDraw front{};
    front.sortOrder = 10;

    sprites.PushBack(back);
    sprites.PushBack(front);

    Spark::SceneDrawListSorter::StableSortSprites(sprites, Spark::SceneSpriteSortMode::SortOrderOnly);

    ASSERT_EQ(sprites.GetSize(), 2U);
    EXPECT_EQ(sprites[0].sortOrder, 0);
    EXPECT_EQ(sprites[1].sortOrder, 10);
}

TEST(SceneDrawListSorterTest, StableSortSpritesUsesWorldYWhenConfigured) {
    Spark::Array<Spark::SceneSpriteDraw> sprites;
    Spark::SceneSpriteDraw low{};
    low.sortOrder = 0;
    low.sortWorldY = 1.0F;
    Spark::SceneSpriteDraw high{};
    high.sortOrder = 0;
    high.sortWorldY = 5.0F;

    sprites.PushBack(low);
    sprites.PushBack(high);

    Spark::SceneDrawListSorter::StableSortSprites(sprites, Spark::SceneSpriteSortMode::SortOrderThenWorldY);

    ASSERT_EQ(sprites.GetSize(), 2U);
    EXPECT_FLOAT_EQ(sprites[0].sortWorldY, 5.0F);
    EXPECT_FLOAT_EQ(sprites[1].sortWorldY, 1.0F);
}

TEST(SceneDrawListSorterTest, StableSortTilemapsByLayerAndWorldY) {
    Spark::Array<Spark::SceneTilemapDraw> draws;
    Spark::SceneTilemapDraw behind{};
    behind.sortingLayerOrder = 0;
    behind.sortOrderBase = 0;
    behind.sortWorldYAnchor = 0.0F;
    Spark::SceneTilemapDraw inFront{};
    inFront.sortingLayerOrder = 5;
    inFront.sortOrderBase = 0;
    inFront.sortWorldYAnchor = 0.0F;

    draws.PushBack(behind);
    draws.PushBack(inFront);

    Spark::SceneDrawListSorter::StableSortTilemaps(draws);

    ASSERT_EQ(draws.GetSize(), 2U);
    EXPECT_EQ(draws[0].sortingLayerOrder, 0);
    EXPECT_EQ(draws[1].sortingLayerOrder, 5);
}

namespace {

void MarkTestPalette(Spark::Array<Spark::Matrix4>& palette, const float marker) {
    palette.Resize(4);
    for (std::size_t ji = 0; ji < palette.GetSize(); ++ji) {
        palette[ji] = Spark::Matrix4::Identity;
        palette[ji].m[0] = marker;
    }
}

}  // namespace

TEST(SceneDrawListSorterTest, StableSortPreservesSkinnedJointPalettes) {
    Spark::Array<Spark::SceneDrawItem> draws;
    for (std::uint32_t si = 0; si < 59U; ++si) {
        Spark::SceneDrawItem item{};
        item.mesh = Spark::SceneMeshSlot::Custom;
        item.drawableSort.sortingLayerOrder = static_cast<std::int16_t>(si % 7);
        item.drawableSort.sortingOrder = static_cast<std::int16_t>(59 - si);
        item.submeshIndex = si;
        MarkTestPalette(item.jointPalette, 10.0F + static_cast<float>(si) * 0.001F);
        draws.PushBack(item);
    }
    Spark::SceneDrawItem fox{};
    fox.mesh = Spark::SceneMeshSlot::Custom;
    fox.drawableSort.sortingLayerOrder = 3;
    fox.drawableSort.sortingOrder = 0;
    fox.submeshIndex = 0;
    MarkTestPalette(fox.jointPalette, 99.0F);
    draws.PushBack(fox);

    Spark::SceneDrawListSorter::StableSortOpaqueDraws(draws);

    std::size_t brainStemDraws = 0;
    std::size_t foxDraws = 0;
    for (std::size_t di = 0; di < draws.GetSize(); ++di) {
        const Spark::SceneDrawItem& draw = draws[di];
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
    Spark::Array<Spark::SceneDrawItem> draws;
    Spark::SharedPtr<Spark::SkinnedMesh> mesh = Spark::MakeShared<Spark::SkinnedMesh>(Spark::Utf8String("test_mesh"));
    Spark::Matrix4 model = Spark::Matrix4::Identity;
    model.m[12] = 1.0F;

    for (std::uint32_t si = 0; si < 59U; ++si) {
        Spark::SceneDrawItem item{};
        item.mesh = Spark::SceneMeshSlot::Custom;
        item.skinnedMesh = mesh;
        item.model = model;
        item.submeshIndex = si;
        MarkTestPalette(item.jointPalette, 42.0F);
        draws.PushBack(item);
    }

    Spark::SceneDrawItem fox{};
    fox.mesh = Spark::SceneMeshSlot::Custom;
    fox.skinnedMesh = Spark::MakeShared<Spark::SkinnedMesh>(Spark::Utf8String("fox"));
    MarkTestPalette(fox.jointPalette, 99.0F);
    draws.PushBack(fox);

    Spark::SceneDrawListSorter::StableSortOpaqueDraws(draws);

    for (std::size_t di = 0; di < draws.GetSize(); ++di) {
        if (draws[di].skinnedMesh.Get() != mesh.Get()) {
            continue;
        }
        if (di % 3U == 1U) {
            draws[di].jointPalette.Clear();
        }
    }

    Spark::SceneDrawListSorter::ReplicateSkinnedJointPalettesPerInstance(draws);

    for (std::size_t di = 0; di < draws.GetSize(); ++di) {
        const Spark::SceneDrawItem& draw = draws[di];
        if (draw.skinnedMesh.Get() != mesh.Get()) {
            continue;
        }
        ASSERT_FALSE(draw.jointPalette.IsEmpty());
        EXPECT_NEAR(draw.jointPalette[0].m[0], 42.0F, 1.0e-4F);
    }
}

TEST(SceneDrawListSorterTest, ArrayGrowthPreservesSkinnedJointPalettes) {
    Spark::Array<Spark::SceneDrawItem> draws;
    draws.Reserve(8);
    for (std::uint32_t si = 0; si < 64U; ++si) {
        Spark::SceneDrawItem item{};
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