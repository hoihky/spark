#pragma once

#include "spark/demo/DemoHelpHud.hpp"
#include "spark/demo/ShellDemoInternalIncludes.hpp"

namespace Spark {

/**
 * Fly-camera sample for **multi-primitive skinned glTF**:
 * <c>BrainStem.glb</c> (many submeshes) via <c>MultiMaterialComponent</c>, plus Fox for single-material contrast.
 */
class SkinnedMultiMaterial3DDemo {
public:
    void Load(GameWorld& world, IEngineContext& context);
    void Unload(GameWorld& world);
    void Simulate(const FrameTiming& timing, IEngineContext& context);
    void Render(Scene& scene, GameWorld& world, IEngineContext& context);

private:
    void CaptureBrainStemSlotBaseline();
    void ApplySlotHighlight(GameWorld& world);

    struct SlotPresentationBaseline {
        Vector3 tint{1.0F, 1.0F, 1.0F};
        float emissiveIntensity = 0.0F;
    };

    Array<SlotPresentationBaseline> brainStemSlotBaseline{};

    Array<GameObject*> roots{};
    FlyCamera camera{};
    DemoHelpHud helpHud{};

    GameObject* brainStemObject = nullptr;
    GameObject* foxReferenceObject = nullptr;

    bool brainStemLoaded = false;
    bool foxLoaded = false;
    std::size_t brainStemSubmeshCount = 0;
    std::size_t materialSlotCount = 0;
    std::size_t highlightedSlot = 0;
};

}  // namespace Spark