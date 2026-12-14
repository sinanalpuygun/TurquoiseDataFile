#pragma once

#include "parse_mdl_commentresult.hpp"
#include <string_view>

namespace TQDF::Parse {
    class ParseComment {
        public:
            ParseComment() = default;
            ~ParseComment() = default;

            [[nodiscard]] Model::SingleCommentResult stripSingleLineComment(std::string_view line) const;
    };
}