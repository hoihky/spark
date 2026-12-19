#include "afire/forge/ForgeLexer.hpp"

#include <cctype>
#include <cstdlib>
#include <cstring>

namespace Afire {

ForgeLexer::ForgeLexer(const char* source) noexcept : src(source != nullptr ? source : "") {}

char ForgeLexer::PeekChar() const noexcept { return src[pos]; }

char ForgeLexer::GetChar() noexcept {
    const char c = src[pos];
    if (c == '\0') {
        return c;
    }
    ++pos;
    if (c == '\n') {
        ++line;
        column = 1;
    } else {
        ++column;
    }
    return c;
}

void ForgeLexer::SkipTrivia() {
    for (;;) {
        char c = PeekChar();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            GetChar();
            continue;
        }
        if (c == '#') {
            while (PeekChar() != '\0' && PeekChar() != '\n') {
                GetChar();
            }
            continue;
        }
        break;
    }
}

ForgeToken ForgeLexer::Peek(ForgeDiagnosticList& diags) {
    if (!hasPeek) {
        peeked = Next(diags);
        hasPeek = true;
    }
    return peeked;
}

ForgeToken ForgeLexer::Next(ForgeDiagnosticList& diags) {
    if (hasPeek) {
        hasPeek = false;
        return peeked;
    }

    SkipTrivia();
    ForgeToken tok{};
    tok.line = line;
    tok.column = column;
    const char c = PeekChar();
    if (c == '\0') {
        tok.kind = ForgeTokenKind::End;
        return tok;
    }

    if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
        Utf8String ident;
        while (std::isalnum(static_cast<unsigned char>(PeekChar())) || PeekChar() == '_') {
            const char ch = GetChar();
            char buf[2] = {ch, '\0'};
            ident.AppendUtf8(buf);
        }
        if (std::strcmp(ident.CStr(), "true") == 0) {
            tok.kind = ForgeTokenKind::BoolTrue;
        } else if (std::strcmp(ident.CStr(), "false") == 0) {
            tok.kind = ForgeTokenKind::BoolFalse;
        } else {
            tok.kind = ForgeTokenKind::Ident;
            tok.text = MoveTemp(ident);
        }
        return tok;
    }

    if (std::isdigit(static_cast<unsigned char>(c)) ||
        (c == '-' && std::isdigit(static_cast<unsigned char>(src[pos + 1])))) {
        char* end = nullptr;
        tok.number = std::strtod(src + pos, &end);
        const auto consumed = static_cast<std::size_t>(end - (src + pos));
        for (std::size_t i = 0; i < consumed; ++i) {
            GetChar();
        }
        tok.kind = ForgeTokenKind::Number;
        return tok;
    }

    if (c == '"') {
        GetChar();
        Utf8String s;
        while (PeekChar() != '\0' && PeekChar() != '"') {
            if (PeekChar() == '\\') {
                GetChar();
                const char esc = GetChar();
                char buf[2] = {esc, '\0'};
                s.AppendUtf8(buf);
            } else {
                const char ch = GetChar();
                char buf[2] = {ch, '\0'};
                s.AppendUtf8(buf);
            }
        }
        if (PeekChar() != '"') {
            diags.Add(ForgeDiagCode::LexError, tok.line, tok.column, "Unterminated string");
            tok.kind = ForgeTokenKind::End;
            return tok;
        }
        GetChar();
        tok.kind = ForgeTokenKind::String;
        tok.text = MoveTemp(s);
        return tok;
    }

    GetChar();
    switch (c) {
        case '=':
            tok.kind = ForgeTokenKind::Eq;
            break;
        case '|':
            tok.kind = ForgeTokenKind::Pipe;
            break;
        case ',':
            tok.kind = ForgeTokenKind::Comma;
            break;
        case ':':
            tok.kind = ForgeTokenKind::Colon;
            break;
        case '(':
            tok.kind = ForgeTokenKind::LParen;
            break;
        case ')':
            tok.kind = ForgeTokenKind::RParen;
            break;
        case '[':
            tok.kind = ForgeTokenKind::LBracket;
            break;
        case ']':
            tok.kind = ForgeTokenKind::RBracket;
            break;
        case '{':
            tok.kind = ForgeTokenKind::LBrace;
            break;
        case '}':
            tok.kind = ForgeTokenKind::RBrace;
            break;
        default:
            diags.Add(ForgeDiagCode::LexError, tok.line, tok.column, "Unexpected character");
            tok.kind = ForgeTokenKind::End;
            break;
    }
    return tok;
}

}  // namespace Afire
