#include "parse_commend.hpp"

namespace TQDF::Parse {
    Model::SingleCommentResult ParseComment::stripSingleLineComment(std::string_view line) const {
        std::string out;
        out.reserve(line.size());

        bool inSingleQuote = false;
        bool inDoubleQuote = false;
        bool foundComment = false;

        for (std::size_t i = 0; i < line.size(); ++i) {
            const char ch = line[i];

            if (ch == '\'' && !inDoubleQuote) {
                if (i == 0 || line[i - 1] != '\\') {
                    inSingleQuote = !inSingleQuote;
                }
                out.push_back(ch);
                continue;
            }

            if (ch == '"' && !inSingleQuote) {
                if (i == 0 || line[i - 1] != '\\') {
                    inDoubleQuote = !inDoubleQuote;
                }
                out.push_back(ch);
                continue;
            }

            if (!inSingleQuote && !inDoubleQuote && ch == '#') {
                foundComment = true;
                break;
            }
            out.push_back(ch);
        }
        return {std::move(out), foundComment};
    }
} 