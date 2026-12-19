#pragma once

#include "afire/core/Array.hpp"
#include "afire/core/Utf8String.hpp"

#include <cstdint>

namespace Afire {

enum class ForgeDiagCode : std::uint16_t {
    Ok = 0,
    LexError = 1,
    ParseError = 2,
    UnknownVerb = 3,
    TypeError = 4,
    UndefinedName = 5,
    JointLimit = 6,
    ExportError = 7,
    EvalError = 8,
    ProviderError = 9,
    IoError = 10,
};

struct ForgeDiagnostic {
    ForgeDiagCode code = ForgeDiagCode::Ok;
    int line = 1;
    int column = 1;
    Utf8String message;
};

struct ForgeDiagnosticList {
    Array<ForgeDiagnostic> items;

    [[nodiscard]] bool HasError() const noexcept {
        for (std::size_t i = 0; i < items.GetSize(); ++i) {
            if (items[i].code != ForgeDiagCode::Ok) {
                return true;
            }
        }
        return false;
    }

    void Add(ForgeDiagCode code, int line, int column, const char* message) {
        ForgeDiagnostic d{};
        d.code = code;
        d.line = line;
        d.column = column;
        d.message = Utf8String(message != nullptr ? message : "");
        items.PushBack(MoveTemp(d));
    }
};

}  // namespace Afire
