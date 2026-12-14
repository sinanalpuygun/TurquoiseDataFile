# pragma once

#include "value_node.hpp"

namespace TQDF::Parse::Model {
    struct TypeParseOutput {
        bool ok{false};
        Data::Node* node{nullptr};
        std::string error{};
    };
}