#pragma once

# include "parse_mdl_subheaderresult.hpp"
#include <string>
#include <string_view>
#include <vector>

namespace TQDF::Parse {



    class ParseSubHeader {
    public:
        ParseSubHeader() = default;
        ~ParseSubHeader() = default;

        [[nodiscard]] Model::SubHeaderResult parseLine(std::string_view line) const;

    private:
        static std::vector<std::string> splitSegments(std::string_view normalizedPath);
    };

} 