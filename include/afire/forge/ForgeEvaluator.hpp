#pragma once

#include "afire/core/UniquePtr.hpp"
#include "afire/forge/ForgeAst.hpp"
#include "afire/forge/ForgeDiagnostics.hpp"
#include "afire/forge/ForgeScene.hpp"

namespace Afire {

class ForgeEvaluator {
public:
    bool Evaluate(const ForgeAstNode& program, ForgeScene& outScene, ForgeDiagnosticList& diags);
};

}  // namespace Afire
