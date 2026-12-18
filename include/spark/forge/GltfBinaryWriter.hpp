#pragma once

#include "spark/core/Utf8String.hpp"
#include "spark/forge/ForgeDiagnostics.hpp"
#include "spark/forge/ForgeScene.hpp"

namespace Spark {

class GltfBinaryWriter {
public:
    /** Writes a glTF 2.0 .glb from an evaluated Forge scene. */
    [[nodiscard]] static bool Write(const ForgeScene& scene, const char* outPath, ForgeDiagnosticList& diags);
};

}  // namespace Spark
