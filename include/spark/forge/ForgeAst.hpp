#pragma once

#include "spark/core/Array.hpp"
#include "spark/core/UniquePtr.hpp"
#include "spark/core/Utf8String.hpp"

#include <cstdint>

namespace Spark {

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

}  // namespace Spark
