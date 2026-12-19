#include <gtest/gtest.h>

#include <cstring>

#include "afire/core/SharedPtr.hpp"
#include "afire/core/Utility.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/render/scene/SceneTextureLayerBudget.hpp"
#include "afire/scene/submit/SceneSubmitTextures.hpp"
#include "afire/scene/submit/SceneTextureLayerOverflow.hpp"
#include "afire/scene/texture/Texture2D.hpp"

namespace {

Afire::SharedPtr<Afire::Texture2D> MakeNamedTexture(const char* name) {
    auto tex = Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String(name));
    Afire::Array<std::uint8_t> rgba{};
    rgba.PushBack(255);
    rgba.PushBack(40);
    rgba.PushBack(40);
    rgba.PushBack(255);
    tex->SetPixels(1U, 1U, Afire::MoveTemp(rgba));
    return tex;
}

[[nodiscard]] bool TextContains(const Afire::Utf8String& text, const char* needle) {
    return needle != nullptr && std::strstr(text.CStr(), needle) != nullptr;
}

}  // namespace

TEST(SceneTextureLayerOverflowTest, RecordsDropAndBuildsOverlay) {
    Afire::SceneRenderParams params{};
    Afire::SceneTextureLayerOverflow::ResetFrame(params);

    for (std::uint32_t i = 0; i < Afire::SceneTextureLayerBudget::kMaxLdrLayers; ++i) {
        const Afire::SharedPtr<Afire::Texture2D> tex = MakeNamedTexture("fill_layer");
        const std::int32_t layer = Afire::FindOrAddSceneTexture(params, tex);
        ASSERT_GE(layer, 0);
    }

    params.draws.Resize(89U);
    params.textureLayerResolveMaterialPath = Afire::Utf8String("models/BrainStem.glb#material/7");
    params.textureLayerResolveMapKind = Afire::SceneTextureMapKind::Albedo;

    const Afire::SharedPtr<Afire::Texture2D> overflowTex = MakeNamedTexture("overflow_albedo.png");
    EXPECT_EQ(-1, Afire::FindOrAddSceneTexture(params, overflowTex));
    EXPECT_EQ(1U, params.textureLayerOverflow.dropCount);
    EXPECT_EQ(89U, params.textureLayerOverflow.litDrawCountAtFirstDrop);

    Afire::SceneTextureLayerOverflow::EmitDebugUx(params);
    ASSERT_GE(params.screenOverlayTexts.GetSize(), 3U);
    EXPECT_TRUE(TextContains(params.screenOverlayTexts[0].text, "OVERFLOW"));
    EXPECT_TRUE(TextContains(params.screenOverlayTexts[1].text, "89"));
    EXPECT_TRUE(TextContains(params.screenOverlayTexts[2].text, "BrainStem"));
}

TEST(SceneTextureLayerOverflowTest, EmitSkipsWhenNoOverflow) {
    Afire::SceneRenderParams params{};
    Afire::SceneTextureLayerOverflow::ResetFrame(params);
    Afire::SceneTextureLayerOverflow::EmitDebugUx(params);
    EXPECT_TRUE(params.screenOverlayTexts.IsEmpty());
}