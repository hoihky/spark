#pragma once

#include "spark/core/Utf8String.hpp"
#include "spark/forge/ForgeDiagnostics.hpp"
#include "spark/forge/ForgeScene.hpp"

namespace Spark {

struct ForgeCompileResult {
    bool ok = false;
    ForgeScene scene{};
    ForgeDiagnosticList diagnostics{};
    Utf8String glbPath;
};

/**
 * Parse + evaluate ForgeLang into a <c>ForgeScene</c>.
 * Does not write glTF; use <c>GltfBinaryWriter</c> or <c>Forge::CompileToGlb</c>.
 */
[[nodiscard]] ForgeCompileResult ForgeCompile(const char* source);

/** Parse, evaluate, and write a .glb to <c>outPath</c>. */
[[nodiscard]] ForgeCompileResult ForgeCompileToGlb(const char* source, const char* outPath);

}  // namespace Spark
