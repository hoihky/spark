#include "afire/engine/EngineContext.hpp"

#include "afire/audio/SoundEngine.hpp"
#include "afire/engine/IFramePresenter.hpp"
#include "afire/render/IRenderTargetService.hpp"
#include "afire/ui/imgui/IImGuiLayer.hpp"
#include "afire/render/platform/Window.hpp"
#include "afire/scene/core/Scene.hpp"

namespace Afire {

EngineContext::EngineContext(Window& w, IFramePresenter& p, IInput& i, SoundEngine& a)
    : window(w), presenter(p), input(i), audio(a) {}

void EngineContext::SetSceneBinding(Scene* scene) noexcept {
    sceneBinding = scene;
}

void EngineContext::BindImGuiLayer(IImGuiLayer& layer) noexcept {
    imguiLayerBinding = &layer;
}

Window& EngineContext::GetWindow() {
    return window;
}

IFramePresenter& EngineContext::GetFramePresenter() {
    return presenter;
}

IInput& EngineContext::GetInput() {
    return input;
}

void EngineContext::GetFramebufferSize(int& outWidth, int& outHeight) const {
    if (presenter.TryGetDrawableSize(outWidth, outHeight)) {
        return;
    }
    window.GetFramebufferSize(outWidth, outHeight);
}

void EngineContext::SetSceneRenderParams(const SceneRenderParams& params) {
    presenter.SetSceneRenderParams(params);
}

bool EngineContext::TryGetMutableSceneRenderParams(SceneRenderParams*& outParams) noexcept {
    return presenter.TryGetMutableSceneRenderParams(outParams);
}

SoundEngine* EngineContext::TryGetSoundEngine() noexcept {
    return &audio;
}

Scene* EngineContext::TryGetScene() noexcept {
    return sceneBinding;
}

IImGuiLayer* EngineContext::TryGetImGuiLayer() noexcept {
    return imguiLayerBinding;
}

IRenderTargetService* EngineContext::TryGetRenderTargetService() noexcept {
    return presenter.TryGetRenderTargetService();
}

}  // namespace Afire
