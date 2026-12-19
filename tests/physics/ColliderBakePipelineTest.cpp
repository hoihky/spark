#include <gtest/gtest.h>

#include "afire/physics/2d/SpatialHashGrid2D.hpp"
#include "afire/physics/2d/colliders/ColliderBakePipeline2D.hpp"
#include "afire/physics/3d/colliders/ColliderBakePipeline3D.hpp"
#include "afire/physics/2d/colliders/IColliderBakeStrategy2D.hpp"
#include "afire/physics/3d/colliders/IColliderBakeStrategy3D.hpp"
#include "afire/scene/core/GameWorld.hpp"

namespace {

class NeverContributesStrategy2D final : public Afire::IColliderBakeStrategy2D {
public:
    [[nodiscard]] bool Contributes(Afire::GameObject& /*object*/) const noexcept override { return false; }

    void Bake(Afire::GameObject& /*object*/, Afire::ColliderBakeContext2D& /*context*/) const override {
        bakeCount += 1;
    }

    mutable int bakeCount = 0;
};

class NeverContributesStrategy3D final : public Afire::IColliderBakeStrategy3D {
public:
    [[nodiscard]] bool Contributes(Afire::GameObject& /*object*/) const noexcept override { return false; }

    void Bake(Afire::GameObject& /*object*/, Afire::ColliderBakeContext3D& /*context*/) const override {
        bakeCount += 1;
    }

    mutable int bakeCount = 0;
};

}  // namespace

TEST(ColliderBakePipelineTest, DefaultPipelineRebuildsEmptyWorld) {
    Afire::GameWorld world{};
    Afire::Array<Afire::Collider2D> colliders{};
    Afire::SpatialHashGrid2D grid{};

    Afire::ColliderBakePipeline2D::GetDefault().Rebuild(world, 4.0F, colliders, grid);
    EXPECT_EQ(colliders.GetSize(), 0U);
    EXPECT_FLOAT_EQ(grid.GetCellSize(), 4.0F);
}

TEST(ColliderBakePipelineTest, CreateDefaultRegistersFourBuiltInStrategies2D) {
    const Afire::ColliderBakePipeline2D pipeline = Afire::ColliderBakePipeline2D::CreateDefault();
    EXPECT_EQ(pipeline.GetStrategyCount(), 4U);
}

TEST(ColliderBakePipelineTest, CreateDefaultRegistersThreeBuiltInStrategies3D) {
    const Afire::ColliderBakePipeline3D pipeline = Afire::ColliderBakePipeline3D::CreateDefault();
    EXPECT_EQ(pipeline.GetStrategyCount(), 3U);
}

TEST(ColliderBakePipelineTest, RegisterStrategyAppendsToPipeline) {
    Afire::ColliderBakePipeline2D pipeline{};
    EXPECT_EQ(pipeline.GetStrategyCount(), 0U);
    pipeline.RegisterStrategy(Afire::UniquePtr<Afire::IColliderBakeStrategy2D>(new NeverContributesStrategy2D()));
    EXPECT_EQ(pipeline.GetStrategyCount(), 1U);
}

TEST(ColliderBakePipelineTest, RebuildDoesNotBakeWhenContributesIsFalse) {
    Afire::ColliderBakePipeline3D pipeline{};
    auto* strategy = new NeverContributesStrategy3D();
    pipeline.RegisterStrategy(Afire::UniquePtr<Afire::IColliderBakeStrategy3D>(strategy));

    Afire::GameWorld world{};
    Afire::Array<Afire::Collider3D> colliders{};
    Afire::SpatialHashGrid3D grid{};
    pipeline.Rebuild(world, 2.0F, colliders, grid);

    EXPECT_EQ(strategy->bakeCount, 0);
    EXPECT_EQ(colliders.GetSize(), 0U);
}
