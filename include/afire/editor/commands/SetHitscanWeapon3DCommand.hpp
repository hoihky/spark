#pragma once

#include "afire/editor/EditorCommandStack.hpp"

namespace Afire {

class GameObject;

namespace Editor {

struct HitscanWeapon3DInspectorState {
    float damage = 34.0F;
    float maxRangeM = 120.0F;
    float fireCooldownSeconds = 0.12F;
    float reloadSeconds = 1.35F;
    int magCapacity = 24;
    int reserveCapacity = 96;
};

class SetHitscanWeapon3DCommand final : public IEditorCommand {
public:
    SetHitscanWeapon3DCommand(
            GameObject& target,
            HitscanWeapon3DInspectorState before,
            HitscanWeapon3DInspectorState after);

    void Undo() override;
    void Redo() override;
    [[nodiscard]] Utf8String GetDescription() const override;

    [[nodiscard]] static bool NearlyEqual(
            const HitscanWeapon3DInspectorState& a,
            const HitscanWeapon3DInspectorState& b) noexcept;
    [[nodiscard]] static HitscanWeapon3DInspectorState Capture(GameObject& target);

private:
    static void Apply(GameObject& target, const HitscanWeapon3DInspectorState& state);

    GameObject* target = nullptr;
    HitscanWeapon3DInspectorState before{};
    HitscanWeapon3DInspectorState after{};
};

}  // namespace Editor
}  // namespace Afire
