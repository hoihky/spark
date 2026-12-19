#pragma once

#include "afire/core/UniquePtr.hpp"
#include "afire/forge/ForgeAst.hpp"
#include "afire/forge/ForgeDiagnostics.hpp"
#include "afire/forge/ForgeLexer.hpp"

namespace Afire {

class ForgeParser {
public:
    explicit ForgeParser(const char* source) noexcept;

    [[nodiscard]] UniquePtr<ForgeAstNode> ParseProgram(ForgeDiagnosticList& diags);

private:
    [[nodiscard]] UniquePtr<ForgeAstNode> ParseStmt(ForgeDiagnosticList& diags);
    [[nodiscard]] UniquePtr<ForgeAstNode> ParseExpr(ForgeDiagnosticList& diags);
    [[nodiscard]] UniquePtr<ForgeAstNode> ParsePrimary(ForgeDiagnosticList& diags);
    [[nodiscard]] UniquePtr<ForgeAstNode> ParseCallTail(
            Utf8String name, int line, int column, ForgeDiagnosticList& diags);
    void ParseArgList(ForgeAstNode& call, ForgeDiagnosticList& diags);

    [[nodiscard]] ForgeToken Peek(ForgeDiagnosticList& diags);
    ForgeToken Consume(ForgeDiagnosticList& diags);
    bool Match(ForgeTokenKind kind, ForgeDiagnosticList& diags);
    bool Expect(ForgeTokenKind kind, const char* what, ForgeDiagnosticList& diags);

    ForgeLexer lexer;
};

}  // namespace Afire
