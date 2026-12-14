# pragma once 

#include "parse_mdl_error.hpp"
#include "value_node.hpp"
#include <optional>

namespace TQDF::Parse::Model {
    struct ParseResult {
        bool ok{false};
        Data::Node* rootSection{nullptr};
        std::optional<ParseError> error{};
    };
}