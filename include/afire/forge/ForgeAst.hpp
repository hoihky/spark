#pragma once

#include "afire/core/Array.hpp"
#include "afire/core/UniquePtr.hpp"
#include "afire/core/Utf8String.hpp"

#include <cstdint>

namespace Afire {

enum class ForgeAstKind : std::uint8_t {
    Number = 0,
    String,
    Bool,
    Ident,
    Tuple,
    List,
    Dict,
    Call,
    Pipe,
    Binding,
    Program,
};

struct ForgeAstNode {
    ForgeAstKind kind = ForgeAstKind::Number;
    int line = 1;
    int column = 1;
    double number = 0.0;
    bool boolean = false;
    Utf8String text;
    Array<UniquePtr<ForgeAstNode>> children;
    Array<Utf8String> keys;  // parallel to children for Dict / named Call args
};

}  // namespace Afire
