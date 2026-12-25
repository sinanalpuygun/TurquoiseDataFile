#pragma once

#include "parse_mdl_error.hpp"
#include "parse_mdl_template_field.hpp"
#include "parse_mdl_template_directive.hpp"

#include <string_view>

namespace TQDF::Parse {



class ParseTemplate {
public:
    [[nodiscard]] static bool isTemplateDirective(std::string_view trimmedLine) noexcept;
    [[nodiscard]] static Model::TemplateDirectiveResult parseDirective(
        std::string_view trimmedLine,
        std::size_t lineNumber = 0
    );
};

} 