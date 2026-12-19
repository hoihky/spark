#pragma once

#include "afire/core/Utf8String.hpp"
#include "afire/editor/EditorProject.hpp"
#include "afire/editor/EditorSelection.hpp"
#include "afire/editor/EditorTypes.hpp"
#include "afire/engine/FrameTiming.hpp"
#include "afire/scene/editor/SceneEditorAssetCatalog.hpp"

namespace Afire {

class GameWorld;
class IEngineContext;
class Scene;

class ISceneEditorAssetBrowserHost;
class SceneEditorContentModel;

namespace Editor {

class EditorCommandStack;
class EditorTextureCatalog;
class EditorViewport;

struct EditorContext {
    GameWorld* world = nullptr;
    Scene* scene = nullptr;
    IEngineContext* engine = nullptr;
    EditorSelection* selection = nullptr;
    EditorProject* project = nullptr;
    EditorCommandStack* commandStack = nullptr;
    EditorViewport* viewport = nullptr;
    EditorTextureCatalog* textureCatalog = nullptr;
    SceneEditorContentModel* contentModel = nullptr;
    SceneEditorAssetCatalog* assetCatalog = nullptr;
    ISceneEditorAssetBrowserHost* assetHost = nullptr;
    EditorMode mode = EditorMode::Edit;
    WorkspaceDimension workspace = WorkspaceDimension::ThreeD;
    Utf8String statusLine;
};

}  // namespace Editor
}  // namespace Afire
