#pragma once

#include "afire/core/Utf8String.hpp"
#include "afire/editor/EditorCommandStack.hpp"

namespace Afire {

class GameObject;

namespace Editor {

struct LevelPortalInspectorState {
    Utf8String destinationScenePath{};
    Utf8String spawnName{"Player"};
    float proximityRadiusM = 2.8F;
    bool enabled = true;
    bool requireInteract = false;
};

class SetLevelPortalCommand final : public IEditorCommand {
public:
    SetLevelPortalCommand(GameObject& target, LevelPortalInspectorState before, LevelPortalInspectorState after);

    void Undo() override;
    void Redo() override;
    [[nodiscard]] Utf8String GetDescription() const override;

    [[nodiscard]] static bool NearlyEqual(const LevelPortalInspectorState& a, const LevelPortalInspectorState& b) noexcept;
    [[nodiscard]] static LevelPortalInspectorState Capture(GameObject& target);

private:
    static void Apply(GameObject& target, const LevelPortalInspectorState& state);

    GameObject* target = nullptr;
    LevelPortalInspectorState before{};
    LevelPortalInspectorState after{};
};

}  // namespace Editor
}  // namespace Afire
