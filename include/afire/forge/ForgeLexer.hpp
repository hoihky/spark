#pragma once

#include "afire/core/Utf8String.hpp"
#include "afire/forge/ForgeDiagnostics.hpp"

#include <cstdint>

namespace Afire {

enum class ForgeTokenKind : std::uint8_t {
    End = 0,
    Ident,
    Number,
    String,
    BoolTrue,
    BoolFalse,
    Eq,
    Pipe,
    Comma,
    Colon,
    LParen,
    RParen,
    LBracket,
    RBracket,
    LBrace,
    RBrace,
};

struct ForgeToken {
    ForgeTokenKind kind = ForgeTokenKind::End;
    int line = 1;
    int column = 1;
    Utf8String text;
    double number = 0.0;
};

class ForgeLexer {
public:
    explicit ForgeLexer(const char* source) noexcept;

    [[nodiscard]] ForgeToken Next(ForgeDiagnosticList& diags);
    [[nodiscard]] ForgeToken Peek(ForgeDiagnosticList& diags);

private:
    void SkipTrivia();
    [[nodiscard]] char PeekChar() const noexcept;
    char GetChar() noexcept;

    const char* src = nullptr;
    std::size_t pos = 0;
    int line = 1;
    int column = 1;
    bool hasPeek = false;
    ForgeToken peeked{};
};

}  // namespace Afire
