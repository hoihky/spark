#include "afire/forge/ForgeLang.hpp"

#include "afire/forge/ForgeEvaluator.hpp"
#include "afire/forge/ForgeParser.hpp"
#include "afire/forge/GltfBinaryWriter.hpp"

namespace Afire {

ForgeCompileResult ForgeCompile(const char* source) {
    ForgeCompileResult result{};
    ForgeParser parser(source != nullptr ? source : "");
    auto program = parser.ParseProgram(result.diagnostics);
    if (!program || result.diagnostics.HasError()) {
        return result;
    }
    ForgeEvaluator evaluator;
    result.ok = evaluator.Evaluate(*program, result.scene, result.diagnostics);
    return result;
}

ForgeCompileResult ForgeCompileToGlb(const char* source, const char* outPath) {
    ForgeCompileResult result = ForgeCompile(source);
    if (!result.ok) {
        return result;
    }
    if (!GltfBinaryWriter::Write(result.scene, outPath, result.diagnostics)) {
        result.ok = false;
        return result;
    }
    result.glbPath = Utf8String(outPath != nullptr ? outPath : "");
    return result;
}

}  // namespace Afire
