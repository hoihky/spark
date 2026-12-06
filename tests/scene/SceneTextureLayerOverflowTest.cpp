#include <gtest/gtest.h>

#include <cstring>

#include "spark/core/SharedPtr.hpp"
#include "spark/core/Utility.hpp"
#include "spark/engine/SceneRenderParams.hpp"
#include "spark/render/scene/SceneTextureLayerBudget.hpp"
#include "spark/scene/submit/SceneSubmitTextures.hpp"
#include "spark/scene/submit/SceneTextureLayerOverflow.hpp"
#include "spark/scene/texture/Texture2D.hpp"

namespace {

Spark::SharedPtr<Spark::Texture2D> MakeNamedTexture(const char* name) {
    auto tex = Spark::MakeShared<Spark::Texture2D>(Spark::Utf8String(name));
    Spark::Array<std::uint8_t> rgba{};
    rgba.PushBack(255);
    rgba.PushBack(40);
    rgba.PushBack(40);
    rgba.PushBack(255);
    tex->SetPixels(1U, 1U, Spark::MoveTemp(rgba));
    return tex;
}

[[nodiscard]] bool TextContains(const Spark::Utf8String& text, const char* needle) {
    return needle != nullptr && std::strstr(text.CStr(), needle) != nullptr;
}

}  // namespace

TEST(SceneTextureLayerOverflowTest, RecordsDropAndBuildsOverlay) {
    Spark::SceneRenderParams params{};
    Spark::SceneTextureLayerOverflow::ResetFrame(params);

    for (std::uint32_t i = 0; i < Spark::SceneTextureLayerBudget::kMaxLdrLayers; ++i) {
        const Spark::SharedPtr<Spark::Texture2D> tex = MakeNamedTexture("fill_layer");
        const std::int32_t layer = Spark::FindOrAddSceneTexture(params, tex);
        ASSERT_GE(layer, 0);
    }

    params.draws.Resize(89U);
    params.textureLayerResolveMaterialPath = Spark::Utf8String("models/BrainStem.glb#material/7");
    params.textureLayerResolveMapKind = Spark::SceneTextureMapKind::Albedo;

    const Spark::SharedPtr<Spark::Texture2D> overflowTex = MakeNamedTexture("overflow_albedo.png");
    EXPECT_EQ(-1, Spark::FindOrAddSceneTexture(params, overflowTex));
    EXPECT_EQ(1U, params.textureLayerOverflow.dropCount);
    EXPECT_EQ(89U, params.textureLayerOverflow.litDrawCountAtFirstDrop);

    Spark::SceneTextureLayerOverflow::EmitDebugUx(params);
    ASSERT_GE(params.screenOverlayTexts.GetSize(), 3U);
    EXPECT_TRUE(TextContains(params.screenOverlayTexts[0].text, "OVERFLOW"));
    EXPECT_TRUE(TextContains(params.screenOverlayTexts[1].text, "89"));
    EXPECT_TRUE(TextContains(params.screenOverlayTexts[2].text, "BrainStem"));
}

TEST(SceneTextureLayerOverflowTest, EmitSkipsWhenNoOverflow) {
    Spark::SceneRenderParams params{};
    Spark::SceneTextureLayerOverflow::ResetFrame(params);
    Spark::SceneTextureLayerOverflow::EmitDebugUx(params);
    EXPECT_TRUE(params.screenOverlayTexts.IsEmpty());
}