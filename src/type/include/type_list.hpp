#pragma once

#include "parse_mdl_type_outpud.hpp"
#include "parse_type.hpp"
#include "type_mdl_code.hpp"

#include <string_view>

namespace TQDF::Type {

class TypeRegistry; 

class TypeList : public Parse::TypeParser {
public:
    explicit TypeList(const TypeRegistry& registry) noexcept : registry_(registry) {}

    [[nodiscard]] Model::TypeCode supportedType() const noexcept override {
        return Model::TypeCode::List;
    }

    [[nodiscard]] Parse::Model::TypeParseOutput parse(
        std::string_view rawValue,
        Guard::GarbageCollector& gc
    ) const override;

private:
    const TypeRegistry& registry_;
};

} 