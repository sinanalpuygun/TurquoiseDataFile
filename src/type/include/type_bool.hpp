# pragma once

# include "parse_type.hpp"
# include "type_mdl_code.hpp"
# include "parse_mdl_type_outpud.hpp"

namespace TQDF::Type {
    class TypeBool final : public Parse::TypeParser {
        public:
            [[nodiscard]] Model::TypeCode supportedType() const noexcept override { return Model::TypeCode::Bool; }
            [[nodiscard]] Parse::Model::TypeParseOutput parse(std::string_view rawValue, Guard::GarbageCollector& gc) const override;
    };
}