#pragma once

#include "parse_mdl_error.hpp"
#include "parse_mdl_template_field.hpp"
#include <optional>


namespace TQDF::Parse::Model {
    struct TemplateDirectiveResult {
        bool ok{false};
        std::optional<TemplateFieldSpec> spec{};
        std::optional<ParseError> error{};
    };
}