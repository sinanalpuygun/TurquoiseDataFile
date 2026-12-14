# pragma once

# include "type_mdl_code.hpp"
# include <string>
namespace TQDF::Type::Model {
    struct KeyAndTypeSpec {
        TypeCode explicitType{TypeCode::Auto};
        std::string key{};
        std::string error{};
    };
}