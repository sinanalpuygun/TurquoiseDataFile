# pragma once

# include "type_mdl_code.hpp"
# include "parse_mdl_type_outpud.hpp"

namespace TQDF::Parse {
    class TypeParser {
        public:
            virtual ~TypeParser() = default;
            [[nodiscard]] virtual TQDF::Type::Model::TypeCode supportedType() const noexcept = 0;
            [[nodiscard]] virtual Model::TypeParseOutput parse(
                std::string_view rawValue,
                Guard::GarbageCollector& gc
            ) const = 0;
    };
}