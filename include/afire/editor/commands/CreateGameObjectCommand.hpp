#pragma once

#include "afire/editor/EditorCommandStack.hpp"
#include "afire/core/Utf8String.hpp"

namespace Afire {

class GameObject;
class GameWorld;
class SceneEditorContentModel;

namespace Editor {

/** Undoable creation of an empty <c>GameObject</c> with a <c>TransformComponent</c>. */
class CreateGameObjectCommand final : public IEditorCommand {
public:
    CreateGameObjectCommand(
            GameWorld& world,
            SceneEditorContentModel& content,
            Utf8String name,
            GameObject* parent);

    void Undo() override;
    void Redo() override;
    [[nodiscard]] Utf8String GetDescription() const override;

    [[nodiscard]] GameObject* GetCreatedObject() const noexcept { return created; }

private:
    void CreateObject();
    void DestroyCreated();

    GameWorld* world = nullptr;
    SceneEditorContentModel* content = nullptr;
    Utf8String objectName{};
    std::uint64_t parentObjectId = 0;
    GameObject* created = nullptr;
};

}  // namespace Editor
}  // namespace Afire
