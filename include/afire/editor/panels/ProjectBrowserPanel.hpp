#pragma once

#include "afire/editor/IEditorPanel.hpp"
#include "afire/core/UniquePtr.hpp"
#include "afire/scene/editor/SceneEditorAssetBrowser.hpp"
#include "afire/scene/editor/SceneEditorAssetCatalog.hpp"
#include "afire/ui/controls/IUiControls.hpp"

namespace Afire::Editor {

class ProjectBrowserPanel final : public IEditorPanel {
public:
    ProjectBrowserPanel();
    ~ProjectBrowserPanel() override = default;

    [[nodiscard]] Utf8String GetPanelId() const override { return Utf8String("project"); }
    [[nodiscard]] Utf8String GetDisplayName() const override { return Utf8String("Assets"); }
    [[nodiscard]] Ui::IUiElement* GetRootElement() noexcept override { return root.Get(); }
    [[nodiscard]] UniquePtr<Ui::IUiElement> ReleaseRootElement() override { return MoveTemp(root); }

    void OnAttach(EditorContext& ctx) override;
    void OnTick(const FrameTiming& timing, EditorContext& ctx) override;

    void BindAssetCatalog(SceneEditorAssetCatalog& catalog) noexcept { assetCatalog = &catalog; }
    SceneEditorAssetBrowser& GetAssetBrowser() noexcept { return assetBrowser; }

private:
    void EnsureBuilt();

    UniquePtr<Ui::IUiElement> root;
    SceneEditorAssetCatalog* assetCatalog = nullptr;
    ISceneEditorAssetBrowserHost* assetHost = nullptr;
    SceneEditorAssetBrowser assetBrowser{};
    bool built = false;
};

}  // namespace Afire::Editor
