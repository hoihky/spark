#include "afire/ecs/components/rendering/TextOverlayComponent.hpp"

#include "afire/core/Utility.hpp"
#include "afire/ecs/GameObject.hpp"

namespace Afire {

void TextOverlayComponent::OnSignal(GameObject& /*owner*/, SignalId /*id*/, const SignalPayload& /*payload*/) {}

void TextOverlayComponent::SetText(Utf8String value) {
    if (text == value) {
        return;
    }
    text = MoveTemp(value);
}

void TextOverlayComponent::SetScreenPosition(float x, float y) {
    screenX = x;
    screenY = y;
}

void TextOverlayComponent::SetFontSizePixels(float px) {
    fontSizePixels = px > 0.0F ? px : 1.0F;
}

void TextOverlayComponent::SetColor(const Vector3& rgb) {
    color = rgb;
}

void TextOverlayComponent::SetAlpha(float a) {
    alpha = a;
}

void TextOverlayComponent::SetVisible(bool v) {
    visible = v;
}

}  // namespace Afire
