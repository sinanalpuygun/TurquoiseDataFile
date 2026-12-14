# pragma once

#include <string>

namespace TQDF::Parse::Model {
    struct ParseError {
        std::size_t lineNumber{0};
        std::string message{};
    };
}