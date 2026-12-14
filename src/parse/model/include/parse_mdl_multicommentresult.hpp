# pragma once

# include <string>

namespace TQDF::Parse::Model {
    struct MultiCommentResult {
        std::string cleanedLine{};
        bool skippedEntireLine{false};
    };
}