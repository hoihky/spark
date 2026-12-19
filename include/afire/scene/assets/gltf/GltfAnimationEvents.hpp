#pragma once

struct cgltf_data;

namespace Afire {

class Skeleton;

/**
 * Loads Afire animation events into a <c>Skeleton</c> from:
 * - Sidecar <c>{model}.afire-anim-events.json</c> next to the glTF file
 *
 * glTF animation <c>extras.afireEvents</c> is reserved for a future cgltf extras hook.
 */
void LoadGltfAnimationEvents(cgltf_data* data, const char* gltfPath, Skeleton& skeleton) noexcept;

}  // namespace Afire
