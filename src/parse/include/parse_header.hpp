#pragma once

# include "parse_mdl_headerresult.hpp"
# include <string_view>

namespace TQDF::Parse {
    class ParseHeader {
        public:
            ParseHeader() = default;
            ~ParseHeader() = default;
            [[nodiscard]] Model::HeaderResult parseLine(std::string_view line) const;
            static bool extractNormalizedBracketBody(std::string_view line, std::string& outNormalized);
            
        private:
            static std::string trimAllWhitespace(std::string_view input);
            static std::string_view extractLastSegment(std::string_view normalizedPath);
            
    };
} 
