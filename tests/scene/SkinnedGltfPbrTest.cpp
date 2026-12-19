#include <gtest/gtest.h>

#include "afire/config.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/ecs/components/rendering/MaterialComponent.hpp"
#include "afire/ecs/components/rendering/MultiMaterialComponent.hpp"
#include "afire/ecs/components/rendering/SkinnedMeshComponent.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/scene/assets/gltf/SkinnedGltfMaterialPresenter.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/submit/SkinnedSceneDrawMaterialApplicator.hpp"
#include "afire/scene/submit/detail/SceneSubmitDetail.hpp"

#include <sys/stat.h>

namespace {

bool IsRegularFile(const char* path) {
    struct stat st {};
    return path != nullptr && stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

}  // namespace

TEST(SkinnedGltfPbrTest, PresenterAndApplicatorBindSkinnedMaterials) {
    Afire::Utf8String foxPath(AFIRE_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(foxPath.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::SkinnedGltfAsset asset = world.Assets().LoadSkinnedGltf(foxPath.CStr());
    ASSERT_TRUE(static_cast<bool>(asset.mesh));
    ASSERT_FALSE(asset.materials.IsEmpty());

    Afire::GameObject* owner = world.CreateGameObject();
    ASSERT_NE(owner, nullptr);
    owner->AddComponent<Afire::SkinnedMeshComponent>(asset.mesh);

    Afire::SkinnedGltfMaterialPresenter presenter{};
    presenter.PresentOn(*owner, asset, foxPath.CStr());

    const Afire::MaterialComponent* material = owner->GetComponent<Afire::MaterialComponent>();
    ASSERT_NE(material, nullptr);

    Afire::SceneRenderParams params{};
    const auto findTexture = [&params](const Afire::SharedPtr<Afire::Texture2D>& texture, Afire::Vector2* uvScale,
                                       Afire::Vector2* uvOffset) -> std::int32_t {
        return Afire::SceneSubmitDetail::FindOrAddSceneTexture(params, texture, uvScale, uvOffset);
    };
    Afire::SkinnedSceneDrawMaterialApplicator applicator(params, findTexture);

    Afire::SceneDrawItem item{};
    applicator.ApplyMaterial(item, *material);
    if (material->GetBaseColorTexture()) {
        EXPECT_GE(item.textureLayer, 0);
    }
    if (material->GetNormalTexture()) {
        EXPECT_GE(item.normalMapLayer, 0);
    }
    if (material->GetMetallicRoughnessTexture()) {
        EXPECT_GE(item.metallicRoughnessMapLayer, 0);
    }
}

TEST(SkinnedGltfPbrTest, MultiPrimitiveSkinnedMeshUsesMultiMaterialPresenter) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::SkinnedGltfAsset asset = world.Assets().LoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(static_cast<bool>(asset.mesh));
    ASSERT_GT(asset.mesh->GetSubmeshes().GetSize(), 1U);

    Afire::GameObject* owner = world.CreateGameObject();
    ASSERT_NE(owner, nullptr);
    owner->AddComponent<Afire::SkinnedMeshComponent>(asset.mesh);

    Afire::SkinnedGltfMaterialPresenter presenter{};
    presenter.PresentOn(*owner, asset, path.CStr());

    const Afire::MultiMaterialComponent* multi = owner->GetComponent<Afire::MultiMaterialComponent>();
    ASSERT_NE(multi, nullptr);
    EXPECT_EQ(multi->GetSlotCount(), asset.materials.GetSize());
    EXPECT_EQ(owner->GetComponent<Afire::MaterialComponent>(), nullptr);
}
