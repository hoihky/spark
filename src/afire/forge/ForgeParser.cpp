#include "afire/forge/ForgeParser.hpp"

#include <cstdio>

namespace Afire {

ForgeParser::ForgeParser(const char* source) noexcept : lexer(source) {}

ForgeToken ForgeParser::Peek(ForgeDiagnosticList& diags) { return lexer.Peek(diags); }

ForgeToken ForgeParser::Consume(ForgeDiagnosticList& diags) { return lexer.Next(diags); }

bool ForgeParser::Match(const ForgeTokenKind kind, ForgeDiagnosticList& diags) {
    if (Peek(diags).kind == kind) {
        Consume(diags);
        return true;
    }
    return false;
}

bool ForgeParser::Expect(const ForgeTokenKind kind, const char* what, ForgeDiagnosticList& diags) {
    if (Match(kind, diags)) {
        return true;
    }
    const ForgeToken t = Peek(diags);
    Utf8String msg("Expected ");
    msg.AppendUtf8(what != nullptr ? what : "token");
    diags.Add(ForgeDiagCode::ParseError, t.line, t.column, msg.CStr());
    return false;
}

UniquePtr<ForgeAstNode> ForgeParser::ParseProgram(ForgeDiagnosticList& diags) {
    auto program = MakeUnique<ForgeAstNode>();
    program->kind = ForgeAstKind::Program;
    while (Peek(diags).kind != ForgeTokenKind::End && !diags.HasError()) {
        auto stmt = ParseStmt(diags);
        if (!stmt) {
            break;
        }
        program->children.PushBack(MoveTemp(stmt));
    }
    return program;
}

UniquePtr<ForgeAstNode> ForgeParser::ParseStmt(ForgeDiagnosticList& diags) {
    ForgeToken t = Peek(diags);
    if (t.kind == ForgeTokenKind::Ident) {
        ForgeToken nameTok = Consume(diags);
        if (Peek(diags).kind == ForgeTokenKind::Eq) {
            Consume(diags);
            auto binding = MakeUnique<ForgeAstNode>();
            binding->kind = ForgeAstKind::Binding;
            binding->line = nameTok.line;
            binding->column = nameTok.column;
            binding->text = MoveTemp(nameTok.text);
            auto expr = ParseExpr(diags);
            if (!expr) {
                return {};
            }
            binding->children.PushBack(MoveTemp(expr));
            return binding;
        }
        // Statement-level call: export(...), loop_clip(...), etc.
        if (Peek(diags).kind == ForgeTokenKind::LParen) {
            return ParseCallTail(MoveTemp(nameTok.text), nameTok.line, nameTok.column, diags);
        }
        diags.Add(ForgeDiagCode::ParseError, nameTok.line, nameTok.column, "Expected '=' or '(' after identifier");
        return {};
    }
    diags.Add(ForgeDiagCode::ParseError, t.line, t.column, "Expected statement");
    return {};
}

UniquePtr<ForgeAstNode> ForgeParser::ParseExpr(ForgeDiagnosticList& diags) {
    auto left = ParsePrimary(diags);
    if (!left) {
        return {};
    }
    while (Match(ForgeTokenKind::Pipe, diags)) {
        ForgeToken pipeName = Consume(diags);
        if (pipeName.kind != ForgeTokenKind::Ident) {
            diags.Add(ForgeDiagCode::ParseError, pipeName.line, pipeName.column, "Expected pipe verb");
            return {};
        }
        auto pipe = MakeUnique<ForgeAstNode>();
        pipe->kind = ForgeAstKind::Pipe;
        pipe->line = pipeName.line;
        pipe->column = pipeName.column;
        pipe->text = MoveTemp(pipeName.text);
        // LHS occupies children[0]; push a matching empty key so named args stay
        // aligned with children (coat(color=...), move, etc.).
        pipe->children.PushBack(MoveTemp(left));
        pipe->keys.PushBack(Utf8String());
        if (Peek(diags).kind == ForgeTokenKind::LParen) {
            ParseArgList(*pipe, diags);
        }
        left = MoveTemp(pipe);
    }
    return left;
}

void ForgeParser::ParseArgList(ForgeAstNode& call, ForgeDiagnosticList& diags) {
    Expect(ForgeTokenKind::LParen, "'('", diags);
    if (Peek(diags).kind == ForgeTokenKind::RParen) {
        Consume(diags);
        return;
    }
    for (;;) {
        Utf8String key;
        if (Peek(diags).kind == ForgeTokenKind::Ident) {
            ForgeToken maybeKey = Peek(diags);
            // Lookahead: ident '=' expr  OR  ident as expression (call/primary)
            Consume(diags);
            if (Peek(diags).kind == ForgeTokenKind::Eq) {
                Consume(diags);
                key = MoveTemp(maybeKey.text);
                auto value = ParseExpr(diags);
                if (!value) {
                    return;
                }
                call.keys.PushBack(MoveTemp(key));
                call.children.PushBack(MoveTemp(value));
            } else if (Peek(diags).kind == ForgeTokenKind::LParen) {
                auto nested = ParseCallTail(MoveTemp(maybeKey.text), maybeKey.line, maybeKey.column, diags);
                call.keys.PushBack(Utf8String());
                call.children.PushBack(MoveTemp(nested));
            } else {
                auto ident = MakeUnique<ForgeAstNode>();
                ident->kind = ForgeAstKind::Ident;
                ident->line = maybeKey.line;
                ident->column = maybeKey.column;
                ident->text = MoveTemp(maybeKey.text);
                call.keys.PushBack(Utf8String());
                call.children.PushBack(MoveTemp(ident));
            }
        } else {
            auto value = ParseExpr(diags);
            if (!value) {
                return;
            }
            call.keys.PushBack(Utf8String());
            call.children.PushBack(MoveTemp(value));
        }
        if (Match(ForgeTokenKind::Comma, diags)) {
            continue;
        }
        break;
    }
    Expect(ForgeTokenKind::RParen, "')'", diags);
}

UniquePtr<ForgeAstNode> ForgeParser::ParseCallTail(
        Utf8String name, const int line, const int column, ForgeDiagnosticList& diags) {
    auto call = MakeUnique<ForgeAstNode>();
    call->kind = ForgeAstKind::Call;
    call->line = line;
    call->column = column;
    call->text = MoveTemp(name);
    ParseArgList(*call, diags);
    return call;
}

UniquePtr<ForgeAstNode> ForgeParser::ParsePrimary(ForgeDiagnosticList& diags) {
    ForgeToken t = Peek(diags);
    if (t.kind == ForgeTokenKind::Number) {
        Consume(diags);
        auto n = MakeUnique<ForgeAstNode>();
        n->kind = ForgeAstKind::Number;
        n->line = t.line;
        n->column = t.column;
        n->number = t.number;
        return n;
    }
    if (t.kind == ForgeTokenKind::String) {
        Consume(diags);
        auto n = MakeUnique<ForgeAstNode>();
        n->kind = ForgeAstKind::String;
        n->line = t.line;
        n->column = t.column;
        n->text = MoveTemp(t.text);
        return n;
    }
    if (t.kind == ForgeTokenKind::BoolTrue || t.kind == ForgeTokenKind::BoolFalse) {
        Consume(diags);
        auto n = MakeUnique<ForgeAstNode>();
        n->kind = ForgeAstKind::Bool;
        n->line = t.line;
        n->column = t.column;
        n->boolean = (t.kind == ForgeTokenKind::BoolTrue);
        return n;
    }
    if (t.kind == ForgeTokenKind::Ident) {
        ForgeToken name = Consume(diags);
        if (Peek(diags).kind == ForgeTokenKind::LParen) {
            return ParseCallTail(MoveTemp(name.text), name.line, name.column, diags);
        }
        auto n = MakeUnique<ForgeAstNode>();
        n->kind = ForgeAstKind::Ident;
        n->line = name.line;
        n->column = name.column;
        n->text = MoveTemp(name.text);
        return n;
    }
    if (t.kind == ForgeTokenKind::LParen) {
        Consume(diags);
        auto first = ParseExpr(diags);
        if (!first) {
            return {};
        }
        if (!Match(ForgeTokenKind::Comma, diags)) {
            Expect(ForgeTokenKind::RParen, "')'", diags);
            return first;
        }
        auto tuple = MakeUnique<ForgeAstNode>();
        tuple->kind = ForgeAstKind::Tuple;
        tuple->line = t.line;
        tuple->column = t.column;
        tuple->children.PushBack(MoveTemp(first));
        auto second = ParseExpr(diags);
        if (!second) {
            return {};
        }
        tuple->children.PushBack(MoveTemp(second));
        if (Match(ForgeTokenKind::Comma, diags)) {
            auto third = ParseExpr(diags);
            if (!third) {
                return {};
            }
            tuple->children.PushBack(MoveTemp(third));
        }
        Expect(ForgeTokenKind::RParen, "')'", diags);
        return tuple;
    }
    if (t.kind == ForgeTokenKind::LBracket) {
        Consume(diags);
        auto list = MakeUnique<ForgeAstNode>();
        list->kind = ForgeAstKind::List;
        list->line = t.line;
        list->column = t.column;
        if (Peek(diags).kind != ForgeTokenKind::RBracket) {
            for (;;) {
                auto item = ParseExpr(diags);
                if (!item) {
                    return {};
                }
                list->children.PushBack(MoveTemp(item));
                if (!Match(ForgeTokenKind::Comma, diags)) {
                    break;
                }
            }
        }
        Expect(ForgeTokenKind::RBracket, "']'", diags);
        return list;
    }
    if (t.kind == ForgeTokenKind::LBrace) {
        Consume(diags);
        auto dict = MakeUnique<ForgeAstNode>();
        dict->kind = ForgeAstKind::Dict;
        dict->line = t.line;
        dict->column = t.column;
        if (Peek(diags).kind != ForgeTokenKind::RBrace) {
            for (;;) {
                ForgeToken key = Consume(diags);
                if (key.kind != ForgeTokenKind::Ident && key.kind != ForgeTokenKind::Number &&
                    key.kind != ForgeTokenKind::String) {
                    diags.Add(ForgeDiagCode::ParseError, key.line, key.column, "Expected dict key");
                    return {};
                }
                Utf8String keyText = key.text;
                if (key.kind == ForgeTokenKind::Number) {
                    char buf[64]{};
                    std::snprintf(buf, sizeof(buf), "%g", key.number);
                    keyText = Utf8String(buf);
                }
                Expect(ForgeTokenKind::Colon, "':'", diags);
                auto value = ParseExpr(diags);
                if (!value) {
                    return {};
                }
                dict->keys.PushBack(MoveTemp(keyText));
                dict->children.PushBack(MoveTemp(value));
                if (!Match(ForgeTokenKind::Comma, diags)) {
                    break;
                }
            }
        }
        Expect(ForgeTokenKind::RBrace, "'}'", diags);
        return dict;
    }
    diags.Add(ForgeDiagCode::ParseError, t.line, t.column, "Expected expression");
    return {};
}

}  // namespace Afire
