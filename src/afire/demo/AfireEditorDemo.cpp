#include "afire/demo/AfireEditorDemo.hpp"

#include "afire/scene/core/Scene.hpp"

namespace Afire {

void AfireEditorDemo::Load(Scene& scene, IEngineContext& context) {
    if (loaded) {
        return;
    }
    editor.OnAttach(scene, context);
    loaded = true;
}

void AfireEditorDemo::Unload(Scene& scene) {
    if (!loaded) {
        return;
    }
    editor.OnDetach(scene);
    loaded = false;
}

void AfireEditorDemo::Simulate(const FrameTiming& timing, Scene& scene, IEngineContext& context) {
    if (!loaded) {
        return;
    }
    editor.OnUpdate(timing, scene, context);
}

void AfireEditorDemo::Render(Scene& scene, IEngineContext& context) {
    if (!loaded) {
        return;
    }
    editor.OnRender(scene, context);
}

}  // namespace Afire
