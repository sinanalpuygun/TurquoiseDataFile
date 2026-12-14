#pragma once

#include "parse_mdl_multicommentresult.hpp"
#include <string_view>

namespace TQDF::Parse {
    class ParseMultiComment {
        public:
            ParseMultiComment() = default;
            ~ParseMultiComment() = default;
        
            [[nodiscard]] Model::MultiCommentResult stripMultiLineComment(std::string_view line);

            void reset() noexcept { inBlockComment_ = false; }
            [[nodiscard]] bool isInBlockComment() const noexcept { return inBlockComment_; }

        private:
            bool inBlockComment_{false};
    };
} 