# pragma once

#include <cstdint>

namespace TQDF::Type::Model {
    enum class TypeCode : uint8_t {
        Auto,
        Bool,
        Int,
        Float,
        String,
        List
    };
}