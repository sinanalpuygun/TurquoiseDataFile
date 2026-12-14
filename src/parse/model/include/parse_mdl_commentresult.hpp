# pragma once

# include <string>

namespace TQDF::Parse::Model {
    struct SingleCommentResult {
        std::string cleanedLine{};
        bool hadComment{false};
    };
}