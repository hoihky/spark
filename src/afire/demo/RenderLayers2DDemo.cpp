#include "afire/demo/RenderLayers2DDemo.hpp"

#include "afire/ecs/components/camera/Camera2DComponent.hpp"
#include "afire/ecs/components/camera/Camera2DRigComponent.hpp"
#include "afire/ecs/components/rendering/BlendModeComponent.hpp"

#include <cmath>
#include <format>

namespace Afire {

namespace {

Afire::GameObject& AddRoot(Afire::GameWorld& w, Afire::Array<Afire::GameObject*>& roots, const char* name) {
    Afire::GameObject* go = w.Entities().Create();
    go->GetName() = Afire::Utf8String(name);
    roots.PushBack(go);
    return *go;
}

Afire::SpriteComponent& AddSprite(
        Afire::GameObject& go,
        const Afire::SharedPtr<Afire::Texture2D>& tex,
        const Afire::Vector4& tint,
        const Afire::Vector4& uv,
        const std::int32_t sortOrder,
        const Afire::SceneBlendMode blend = Afire::kSceneBlendModeDefault) {
    if (blend != Afire::kSceneBlendModeDefault) {
        go.AddComponent<Afire::BlendModeComponent>(blend);
    }
    return *go.AddComponent<Afire::SpriteComponent>(tex, tint, uv, sortOrder);
}

void PlaceSprite(
        Afire::TransformComponent& tr,
        const Afire::Vector3& center,
        const Afire::Vector2& halfSize,
        const float z = 0.0F) {
    tr.SetTranslation({center.x, center.y, z});
    tr.SetScale({halfSize.x * 2.0F, halfSize.y * 2.0F, 1.0F});
}

Afire::SpriteAnimatorComponent& AddFarmerAnimator(
        Afire::GameObject& go,
        const std::uint32_t atlasCols) {
    auto& anim = *go.AddComponent<Afire::SpriteAnimatorComponent>();
    anim.SetUniformGrid(atlasCols, RenderLayers2DDemo::kFarmerAtlasRows);
    anim.AddClip(Afire::SpriteAnimationClip{0, 1, 1.0F, true});
    anim.AddClip(Afire::SpriteAnimationClip{1, 2, 9.0F, true});
    anim.SetClipIndex(0);
    return anim;
}

}  // namespace

Afire::Vector4 RenderLayers2DDemo::FarmTileUv(const std::uint32_t tileOneBased) const noexcept {
    if (usingKenneyTiles) {
        return DemoAssets::KenneySimplifiedPlatformerTileUv(tileOneBased);
    }
    const float u = static_cast<float>((tileOneBased - 1U) % 4U) * 0.25F;
    return Afire::Vector4{u, 0.0F, u + 0.25F, 0.5F};
}

Afire::Vector4 RenderLayers2DDemo::FarmerFrameUv(const std::uint32_t frameIndex) const noexcept {
    return Afire::SpriteAnimatorComponent::ComputeUniformGridUv(farmerAtlasCols, kFarmerAtlasRows, frameIndex);
}

void RenderLayers2DDemo::Load(Afire::GameWorld& w, Afire::IEngineContext& context) {
    Unload(w);
    (void)context;
    roots.Clear();
    brokenShadowOnTop = true;
    sceneTime = 0.0F;

    farmTilesTex = Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String("FarmTilesheet"));
    usingKenneyTiles = DemoAssets::TryLoadKenneySimplifiedPlatformerTilesheet(*farmTilesTex);
    if (!usingKenneyTiles) {
        *farmTilesTex = Afire::Texture2D::CreateCheckerboard(
                256,
                32,
                Afire::Vector3{0.42F, 0.62F, 0.28F},
                Afire::Vector3{0.55F, 0.38F, 0.22F});
        farmTilesTex->GetName() = Afire::Utf8String("FarmTilesFallback");
    }
    w.Assets().RegisterTexture(farmTilesTex, "afire/render_layers/farm_tiles");

    farmerAtlasTex = Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String("FarmFarmerAtlas"));
    usingKenneyFarmer = DemoAssets::TryBuildKenneyPlayerAtlas(*farmerAtlasTex, farmerAtlasCols);
    if (!usingKenneyFarmer) {
        *farmerAtlasTex = DemoAssets::MakePlayerRunAtlasFallback();
        farmerAtlasCols = DemoAssets::kPlayerAtlasFallbackCols;
    }
    w.Assets().RegisterTexture(farmerAtlasTex, "afire/render_layers/farmer_atlas");

    cropItemTex = Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String("FarmCropItem"));
    usingKenneyCrop = DemoAssets::TryLoadKenneyGemCollectible(*cropItemTex);
    if (!usingKenneyCrop) {
        *cropItemTex = DemoAssets::MakeGemTextureFallback();
        cropItemTex->GetName() = Afire::Utf8String("FarmCropFallback");
    }
    w.Assets().RegisterTexture(cropItemTex, "afire/render_layers/crop_item");

    Afire::RenderLayerRegistry& layers = Afire::RenderLayerRegistry::Instance();
    const Afire::RenderLayerId backgroundLayer = layers.FindLayerIdByName("Background");
    const Afire::RenderLayerId charactersLayer = layers.FindLayerIdByName("Characters");
    const Afire::RenderLayerId effectsLayer = layers.FindLayerIdByName("Effects");

  {
        Afire::GameObject& farm = AddRoot(w, roots, "FarmTilemap");
        farm.AddComponent<Afire::RenderLayerComponent>(backgroundLayer);
        farm.AddComponent<Afire::TransformComponent>();
        Afire::TilemapComponent* tm = farm.AddComponent<Afire::TilemapComponent>(
                farmTilesTex,
                kFarmMapW,
                kFarmMapH,
                DemoAssets::kKenneyTilesheetCols,
                DemoAssets::kKenneyTilesheetRows,
                kTileWorld,
                0);
        for (std::uint32_t y = 0; y < kFarmMapH; ++y) {
            for (std::uint32_t x = 0; x < kFarmMapW; ++x) {
                std::uint16_t tile = 1U;
                if (y == 0U || y == kFarmMapH - 1U) {
                    tile = 1U;
                } else if ((y % 2U) == 1U) {
                    tile = static_cast<std::uint16_t>(2U + (x % 2U));
                } else {
                    tile = 1U;
                }
                tm->SetTile(x, y, tile);
            }
        }
    }

    auto addFencePost = [&](const char* name, const float x, const float y) {
        Afire::GameObject& post = AddRoot(w, roots, name);
        post.AddComponent<Afire::RenderLayerComponent>(backgroundLayer);
        Afire::TransformComponent& tr = *post.AddComponent<Afire::TransformComponent>();
        PlaceSprite(tr, {x, y, 0.0F}, {0.45F, 0.55F}, 0.015F);
        AddSprite(
                post,
                farmTilesTex,
                Afire::Vector4{0.92F, 0.90F, 0.84F, 1.0F},
                FarmTileUv(20U),
                2);
    };
    addFencePost("FencePostL", 0.6F, 7.1F);
    addFencePost("FencePostM", 7.0F, 7.1F);
    addFencePost("FencePostR", 13.4F, 7.1F);

    auto addCropPatch = [&](const char* name, const float x, const float y, const std::int32_t order) {
        Afire::GameObject& crop = AddRoot(w, roots, name);
        crop.AddComponent<Afire::RenderLayerComponent>(backgroundLayer);
        Afire::TransformComponent& tr = *crop.AddComponent<Afire::TransformComponent>();
        PlaceSprite(tr, {x, y, 0.0F}, {0.22F, 0.28F}, 0.02F);
        const Afire::Vector3 tint{
                0.35F + 0.12F * std::sin(x * 0.7F),
                0.78F + 0.08F * std::cos(y * 0.5F),
                0.22F};
        AddSprite(
                crop,
                cropItemTex,
                Afire::Vector4{tint.x, tint.y, tint.z, 1.0F},
                Afire::Vector4{0.0F, 0.0F, 1.0F, 1.0F},
                order);
    };
    addCropPatch("CropA", 2.5F, 2.5F, 3);
    addCropPatch("CropB", 5.5F, 4.5F, 4);
    addCropPatch("CropC", 9.0F, 2.5F, 3);
    addCropPatch("CropD", 11.5F, 4.5F, 4);

    {
        Afire::GameObject& barn = AddRoot(w, roots, "Barn");
        barn.AddComponent<Afire::RenderLayerComponent>(backgroundLayer);
        Afire::TransformComponent& tr = *barn.AddComponent<Afire::TransformComponent>();
        PlaceSprite(tr, {7.0F, 7.55F, 0.0F}, {2.2F, 0.85F}, 0.012F);
        AddSprite(
                barn,
                farmTilesTex,
                Afire::Vector4{0.78F, 0.42F, 0.28F, 0.95F},
                FarmTileUv(40U),
                1);
    }

    const Afire::Vector4 farmerTint{1.0F, 1.0F, 1.0F, 1.0F};
    const Afire::Vector4 shadowTint{0.08F, 0.10F, 0.06F, 0.70F};
    const Afire::Vector4 hatTint{0.92F, 0.82F, 0.38F, 0.98F};

    {
        Afire::GameObject& brokenFarmer = AddRoot(w, roots, "BrokenFarmer");
        brokenFarmer.AddComponent<Afire::RenderLayerComponent>(charactersLayer);
        brokenFarmerTr = brokenFarmer.AddComponent<Afire::TransformComponent>();
        PlaceSprite(*brokenFarmerTr, {4.0F, 3.6F, 0.0F}, {kFarmerDrawScaleX * 0.5F, kFarmerDrawScaleY * 0.5F}, 0.04F);
        AddSprite(brokenFarmer, farmerAtlasTex, farmerTint, FarmerFrameUv(0U), 10);
        brokenFarmerAnim = &AddFarmerAnimator(brokenFarmer, farmerAtlasCols);

        Afire::GameObject& brokenHat = AddRoot(w, roots, "BrokenHat");
        brokenHat.AddComponent<Afire::RenderLayerComponent>(charactersLayer);
        brokenHatTr = brokenHat.AddComponent<Afire::TransformComponent>();
        PlaceSprite(*brokenHatTr, {4.0F, 4.35F, 0.0F}, {0.28F, 0.14F}, 0.05F);
        AddSprite(
                brokenHat,
                cropItemTex,
                hatTint,
                Afire::Vector4{0.0F, 0.0F, 1.0F, 1.0F},
                20);

        brokenShadowGo = &AddRoot(w, roots, "BrokenShadow");
        brokenShadowGo->AddComponent<Afire::RenderLayerComponent>(charactersLayer);
        Afire::TransformComponent& shadowTr = *brokenShadowGo->AddComponent<Afire::TransformComponent>();
        PlaceSprite(shadowTr, {4.15F, 3.15F, 0.0F}, {0.42F, 0.10F}, 0.02F);
        Afire::SpriteComponent& shadowSp =
                AddSprite(*brokenShadowGo, farmerAtlasTex, shadowTint, FarmerFrameUv(0U), 50);
        brokenShadowGo->AddComponent<Afire::BlendModeComponent>(Afire::SceneBlendMode::Multiply);
        shadowSp.SetSortOrder(50);
    }

    {
        Afire::GameObject& groupedRoot = AddRoot(w, roots, "GroupedFarmerRoot");
        groupedRoot.AddComponent<Afire::RenderLayerComponent>(charactersLayer);
        groupedRoot.AddComponent<Afire::SortingGroupComponent>(100);
        groupedRootTr = groupedRoot.AddComponent<Afire::TransformComponent>();
        groupedRootTr->SetTranslation({10.5F, 3.6F, 0.0F});

        Afire::GameObject& groupedShadow = AddRoot(w, roots, "GroupedShadow");
        groupedShadow.SetParent(&groupedRoot);
        Afire::TransformComponent& shadowTr = *groupedShadow.AddComponent<Afire::TransformComponent>();
        PlaceSprite(shadowTr, {0.15F, -0.45F, 0.0F}, {0.42F, 0.10F}, 0.02F);
        AddSprite(groupedShadow, farmerAtlasTex, shadowTint, FarmerFrameUv(0U), 0);
        groupedShadow.AddComponent<Afire::BlendModeComponent>(Afire::SceneBlendMode::Multiply);

        Afire::GameObject& groupedBody = AddRoot(w, roots, "GroupedFarmer");
        groupedBody.SetParent(&groupedRoot);
        Afire::TransformComponent& bodyTr = *groupedBody.AddComponent<Afire::TransformComponent>();
        groupedFarmerTr = &bodyTr;
        PlaceSprite(bodyTr, {0.0F, 0.0F, 0.0F}, {kFarmerDrawScaleX * 0.5F, kFarmerDrawScaleY * 0.5F}, 0.04F);
        AddSprite(groupedBody, farmerAtlasTex, farmerTint, FarmerFrameUv(0U), 1);
        groupedFarmerAnim = &AddFarmerAnimator(groupedBody, farmerAtlasCols);

        Afire::GameObject& groupedHat = AddRoot(w, roots, "GroupedHat");
        groupedHat.SetParent(&groupedRoot);
        Afire::TransformComponent& hatTr = *groupedHat.AddComponent<Afire::TransformComponent>();
        PlaceSprite(hatTr, {0.0F, 0.75F, 0.0F}, {0.28F, 0.14F}, 0.05F);
        AddSprite(
                groupedHat,
                cropItemTex,
                hatTint,
                Afire::Vector4{0.0F, 0.0F, 1.0F, 1.0F},
                2);
    }

    {
        fxSparkleGo = &AddRoot(w, roots, "HarvestSparkle");
        fxSparkleGo->AddComponent<Afire::RenderLayerComponent>(effectsLayer);
        Afire::TransformComponent& tr = *fxSparkleGo->AddComponent<Afire::TransformComponent>();
        PlaceSprite(tr, {7.0F, 5.2F, 0.0F}, {0.32F, 0.32F}, 0.06F);
        fxSparkleGo->AddComponent<Afire::BlendModeComponent>(Afire::SceneBlendMode::Additive);
        AddSprite(
                *fxSparkleGo,
                cropItemTex,
                Afire::Vector4{1.0F, 0.95F, 0.55F, 0.9F},
                Afire::Vector4{0.0F, 0.0F, 1.0F, 1.0F},
                0);
    }

    {
        Afire::GameObject& camGo = AddRoot(w, roots, "MainCamera");
        mainCameraGo = &camGo;
        Afire::TransformComponent& camTr = *camGo.AddComponent<Afire::TransformComponent>();
        camTr.SetTranslation({kFarmMapW * kTileWorld * 0.5F, kFarmMapH * kTileWorld * 0.48F, 0.0F});
        mainCamera = camGo.AddComponent<Afire::Camera2DComponent>();
        mainCamera->SetHalfExtentY(5.2F);
        mainCamera->SetPriority(10);
        Afire::Camera2DRigComponent* rig = camGo.AddComponent<Afire::Camera2DRigComponent>();
        rig->SetMode(Afire::Camera2DRigMode::Manual);
    }

    hudGo = &AddRoot(w, roots, "Hud");
    hudText = hudGo->AddComponent<Afire::TextOverlayComponent>();
    hudText->SetScreenPosition(Afire::DemoHud::kScreenMargin, Afire::DemoHud::kScreenMargin);
    DemoHud::Apply(*hudText, false);
    hudText->SetVisible(false);
    {
        const char* art = usingKenneyTiles && usingKenneyFarmer ? "Kenney farm art" : "procedural farm fallback";
        hudText->SetText(Afire::Utf8String(
                std::format(
                        "Farming RPG render layers ({}) — WASD: lone farmer · IJKL: grouped farmer · Q: broken shadow · "
                        "ESC menu",
                        art)
                        .c_str()));
    }
}

void RenderLayers2DDemo::Unload(Afire::GameWorld& w) {
    for (std::size_t i = 0; i < roots.GetSize(); ++i) {
        if (roots[i] != nullptr) {
            w.DestroyGameObject(roots[i]);
        }
    }
    roots.Clear();
    farmTilesTex.Reset();
    farmerAtlasTex.Reset();
    cropItemTex.Reset();
    brokenShadowGo = nullptr;
    brokenFarmerTr = nullptr;
    brokenHatTr = nullptr;
    brokenFarmerAnim = nullptr;
    groupedRootTr = nullptr;
    groupedFarmerTr = nullptr;
    groupedFarmerAnim = nullptr;
    fxSparkleGo = nullptr;
    hudGo = nullptr;
    hudText = nullptr;
    mainCameraGo = nullptr;
    mainCamera = nullptr;
}

void RenderLayers2DDemo::Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context) {
    Afire::IInput& in = context.GetInput();
    const float dt = timing.deltaTimeSeconds;
    sceneTime += dt;

    const float move = 4.8F * dt;
    auto updateFarmerFacing = [](Afire::TransformComponent* tr, const bool movingLeft, bool& facingLeft) {
        if (tr == nullptr) {
            return;
        }
        if (movingLeft) {
            facingLeft = true;
        }
        Afire::Vector3 s = tr->GetLocalTransform().scale;
        s.x = std::fabs(s.x) * (facingLeft ? -1.0F : 1.0F);
        tr->SetScale(s);
    };
    auto setWalkClip = [](Afire::SpriteAnimatorComponent* anim, const bool walking) {
        if (anim == nullptr) {
            return;
        }
        anim->SetClipIndex(walking ? 1U : 0U);
    };

    if (brokenFarmerTr != nullptr) {
        Afire::Vector3 p = brokenFarmerTr->GetLocalTransform().translation;
        bool walking = false;
        if (in.IsKeyDown(GLFW_KEY_W)) {
            p.y += move;
            walking = true;
        }
        if (in.IsKeyDown(GLFW_KEY_S)) {
            p.y -= move;
            walking = true;
        }
        if (in.IsKeyDown(GLFW_KEY_A)) {
            p.x -= move;
            walking = true;
            brokenFacingLeft = true;
        }
        if (in.IsKeyDown(GLFW_KEY_D)) {
            p.x += move;
            walking = true;
            brokenFacingLeft = false;
        }
        brokenFarmerTr->SetTranslation({p.x, p.y, 0.04F});
        updateFarmerFacing(brokenFarmerTr, brokenFacingLeft, brokenFacingLeft);
        setWalkClip(brokenFarmerAnim, walking);

        if (brokenShadowGo != nullptr) {
            if (Afire::TransformComponent* shadowTr = brokenShadowGo->GetComponent<Afire::TransformComponent>()) {
                shadowTr->SetTranslation({p.x + 0.15F, p.y - 0.45F, 0.02F});
            }
        }
        if (brokenHatTr != nullptr) {
            brokenHatTr->SetTranslation({p.x, p.y + 0.75F, 0.05F});
        }
    }

    if (groupedRootTr != nullptr) {
        Afire::Vector3 p = groupedRootTr->GetLocalTransform().translation;
        bool walking = false;
        if (in.IsKeyDown(GLFW_KEY_I)) {
            p.y += move;
            walking = true;
        }
        if (in.IsKeyDown(GLFW_KEY_K)) {
            p.y -= move;
            walking = true;
        }
        if (in.IsKeyDown(GLFW_KEY_J)) {
            p.x -= move;
            walking = true;
            groupedFacingLeft = true;
        }
        if (in.IsKeyDown(GLFW_KEY_L)) {
            p.x += move;
            walking = true;
            groupedFacingLeft = false;
        }
        groupedRootTr->SetTranslation({p.x, p.y, 0.0F});
        updateFarmerFacing(groupedFarmerTr, groupedFacingLeft, groupedFacingLeft);
        setWalkClip(groupedFarmerAnim, walking);
    }

    if (in.IsKeyPressedThisFrame(GLFW_KEY_Q) && brokenShadowGo != nullptr) {
        brokenShadowOnTop = !brokenShadowOnTop;
        if (Afire::SpriteComponent* shadowSp = brokenShadowGo->GetComponent<Afire::SpriteComponent>()) {
            shadowSp->SetSortOrder(brokenShadowOnTop ? 50 : 5);
        }
    }

    if (fxSparkleGo != nullptr) {
        if (Afire::TransformComponent* tr = fxSparkleGo->GetComponent<Afire::TransformComponent>()) {
            const float bob = std::sin(sceneTime * 2.8F) * 0.22F;
            const float sway = std::cos(sceneTime * 1.9F) * 0.28F;
            tr->SetTranslation({7.0F + sway, 5.2F + bob, 0.06F});
        }
    }

    if (hudText != nullptr) {
        DemoHud::SyncHelpOverlayVisibility(*hudText);
        if (hudText->IsVisible()) {
            const char* shadowState =
                    brokenShadowOnTop ? "shadow covers farmer (broken)" : "shadow under farmer (fixed)";
            const char* art = usingKenneyTiles && usingKenneyFarmer ? "Kenney" : "fallback";
            hudText->SetText(Afire::Utf8String(
                    std::format(
                            "Farming RPG layers — {} art\n"
                            "Background: tilemap + fence + crops · Characters: farmers (Y-sort) · Effects: harvest sparkle\n"
                            "Left farmer (no group): {} · Right farmer: SortingGroup shadow→body→hat · Q toggles shadow",
                            art,
                            shadowState)
                            .c_str()));
        }
    }
}

void RenderLayers2DDemo::Render(
        Afire::Scene& /*scene*/,
        Afire::GameWorld& world,
        Afire::IEngineContext& context) {
    Afire::LitSceneSubmitOptions litOptions{};
    litOptions.WithDirectionalLight(
                    Afire::Vector3{0.35F, 0.88F, 0.48F}.Normalized(),
                    Afire::Vector3{1.0F, 0.98F, 0.92F},
                    0.95F)
            .WithAmbient(Afire::Vector3{0.42F, 0.52F, 0.38F})
            .WithSceneTime(sceneTime)
            .WithSpriteSortMode(Afire::SceneSpriteSortMode::SortOrderThenWorldY);
    (void)world.Rendering().SubmitLitWithCamera(context, litOptions);
}

}  // namespace Afire
