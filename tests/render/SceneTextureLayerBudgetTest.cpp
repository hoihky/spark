#include <gtest/gtest.h>

#include "afire/engine/SceneRenderParams.hpp"
#include "afire/render/scene/SceneTextureLayerBudget.hpp"
#include "afire/render/scene/VulkanSceneHdrTextureUploader.hpp"
#include "afire/render/scene/VulkanSceneTextureUploader.hpp"

TEST(SceneTextureLayerBudgetTest, EngineUploadersMatchShaderClampConstants) {
    EXPECT_EQ(Afire::SceneRenderParams::MaxSceneTextures, Afire::SceneTextureLayerBudget::kMaxLdrLayers);
    EXPECT_EQ(Afire::SceneRenderParams::MaxSceneHdrTextures, Afire::SceneTextureLayerBudget::kMaxHdrLayers);
    EXPECT_EQ(Afire::VulkanSceneTextureUploader::kLayerCount, Afire::SceneTextureLayerBudget::kMaxLdrLayers);
    EXPECT_EQ(Afire::VulkanSceneHdrTextureUploader::kLayerCount, Afire::SceneTextureLayerBudget::kMaxHdrLayers);
    EXPECT_EQ(63U, Afire::SceneTextureLayerBudget::kMaxLdrLayerIndex);
    EXPECT_EQ(7U, Afire::SceneTextureLayerBudget::kMaxHdrLayerIndex);
}