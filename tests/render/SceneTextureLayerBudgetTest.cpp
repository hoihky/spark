#include <gtest/gtest.h>

#include "spark/engine/SceneRenderParams.hpp"
#include "spark/render/scene/SceneTextureLayerBudget.hpp"
#include "spark/render/scene/VulkanSceneHdrTextureUploader.hpp"
#include "spark/render/scene/VulkanSceneTextureUploader.hpp"

TEST(SceneTextureLayerBudgetTest, EngineUploadersMatchShaderClampConstants) {
    EXPECT_EQ(Spark::SceneRenderParams::MaxSceneTextures, Spark::SceneTextureLayerBudget::kMaxLdrLayers);
    EXPECT_EQ(Spark::SceneRenderParams::MaxSceneHdrTextures, Spark::SceneTextureLayerBudget::kMaxHdrLayers);
    EXPECT_EQ(Spark::VulkanSceneTextureUploader::kLayerCount, Spark::SceneTextureLayerBudget::kMaxLdrLayers);
    EXPECT_EQ(Spark::VulkanSceneHdrTextureUploader::kLayerCount, Spark::SceneTextureLayerBudget::kMaxHdrLayers);
    EXPECT_EQ(63U, Spark::SceneTextureLayerBudget::kMaxLdrLayerIndex);
    EXPECT_EQ(7U, Spark::SceneTextureLayerBudget::kMaxHdrLayerIndex);
}