#pragma once

#include "afire/core/Utf8String.hpp"
#include "afire/forge/ForgeDiagnostics.hpp"
#include "afire/forge/ForgeScene.hpp"

namespace Afire {

class GltfBinaryWriter {
public:
    /** Writes a glTF 2.0 .glb from an evaluated Forge scene. */
    [[nodiscard]] static bool Write(const ForgeScene& scene, const char* outPath, ForgeDiagnosticList& diags);
};

}  // namespace Afire
