# include "parse_sub_header.hpp"
# include "parse_header.hpp"

namespace TQDF::Parse {

    Model::SubHeaderResult ParseSubHeader::parseLine(std::string_view line) const {
        std::string normalized;
        if (!ParseHeader::extractNormalizedBracketBody(line, normalized)) {
            return {Model::HeaderKind::Invalid, {}, {}};
        }

        if (normalized == "end") {
            return {Model::HeaderKind::Closing, {}, {}};
        }

        std::vector<std::string> parts = splitSegments(normalized);
        if (parts.empty()) {
            return {Model::HeaderKind::Invalid, {}, {}};
        }

        return {Model::HeaderKind::Opening, normalized, std::move(parts)};
    }

    std::vector<std::string> ParseSubHeader::splitSegments(std::string_view normalizedPath) {
        std::vector<std::string> segments;
        std::size_t start = 0;

        while (start < normalizedPath.size()) {
            const std::size_t dotPos = normalizedPath.find('.', start);
            if (dotPos == std::string_view::npos) {
                segments.emplace_back(normalizedPath.substr(start));
                break;
            }
            segments.emplace_back(normalizedPath.substr(start, dotPos - start));
            start = dotPos + 1;
        }

        return segments;
    }

} 