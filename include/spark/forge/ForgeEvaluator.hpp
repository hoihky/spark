#pragma once

#include "spark/core/UniquePtr.hpp"
#include "spark/forge/ForgeAst.hpp"
#include "spark/forge/ForgeDiagnostics.hpp"
#include "spark/forge/ForgeScene.hpp"

namespace Spark {

class ForgeEvaluator {
public:
    bool Evaluate(const ForgeAstNode& program, ForgeScene& outScene, ForgeDiagnosticList& diags);
};

}  // namespace Spark
