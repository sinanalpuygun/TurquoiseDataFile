#include "parse_multi_command.hpp"

namespace TQDF::Parse {
    Model::MultiCommentResult ParseMultiComment::stripMultiLineComment(std::string_view line) {
        std::string out;
        out.reserve(line.size());

        std::size_t i = 0;
        const std::size_t n = line.size();
        bool inSingleQuote = false;
        bool inDoubleQuote = false;

        while (i < n) {
            if (inBlockComment_) {
                const std::size_t closePos = line.find("*#", i);
                if (closePos == std::string_view::npos) {
                    return {std::string{}, out.empty()};
                }
                inBlockComment_ = false;
                i = closePos + 2;
                continue;
            }

            const char ch = line[i];

            if (ch == '\'' && !inDoubleQuote) {
                if (i == 0 || line[i - 1] != '\\') {
                    inSingleQuote = !inSingleQuote;
                }
                out.push_back(ch);
                ++i;
                continue;
            }

            if (ch == '"' && !inSingleQuote) {
                if (i == 0 || line[i - 1] != '\\') {
                    inDoubleQuote = !inDoubleQuote;
                }
                out.push_back(ch);
                ++i;
                continue;
            }

            if (!inSingleQuote && !inDoubleQuote && ch == '#' && (i + 1) < n && line[i + 1] == '*') {
                inBlockComment_ = true;
                i += 2;
                continue;
            }

            out.push_back(ch);
            ++i;
        }

        return {std::move(out), false};
    }
}