#pragma once

#include "parse_mdl_type_outpud.hpp"
#include "parse_type.hpp"
#include "type_bool.hpp"
#include "type_float.hpp"
#include "type_int.hpp"
#include "type_list.hpp"
#include "type_mdl_spec.hpp"
#include "type_string.hpp"
#include <string_view>

namespace TQDF::Type {

class TypeRegistry {
public:
    TypeRegistry();

    [[nodiscard]] static Model::KeyAndTypeSpec parseLhs(std::string_view lhs);
    [[nodiscard]] const Parse::TypeParser* findParser(Model::TypeCode code) const noexcept;
    [[nodiscard]] Parse::Model::TypeParseOutput parseWithType(
        Model::TypeCode code,
        std::string_view rawValue,
        Guard::GarbageCollector& gc
    ) const;
    [[nodiscard]] Parse::Model::TypeParseOutput parseElement(
        std::string_view rawElement,
        Guard::GarbageCollector& gc
    ) const;

private:
    TypeBool boolParser_{};
    TypeInt intParser_{};
    TypeFloat floatParser_{};
    TypeString stringParser_{};
    TypeList listParser_{*this};
};

} 