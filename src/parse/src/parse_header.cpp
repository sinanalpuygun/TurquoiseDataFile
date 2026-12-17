#include "parse_header.hpp"

#include <cctype>

namespace TQDF::Parse {
    namespace {
        bool isSpaceChar(unsigned char ch) noexcept {
            return std::isspace(ch) != 0;
        }
        std::string toLowerAscii(std::string_view input) {
            std::string lower;
            lower.reserve(input.size());
            for (char ch : input) {
                const unsigned char uch = static_cast<unsigned char>(ch);
                lower.push_back(static_cast<char>(std::tolower(uch)));
            }
            return lower;
        }
    }

    std::string ParseHeader::trimAllWhitespace(std::string_view input) {
        std::string result;
        result.reserve(input.size());

        for (char ch : input) {
            if (!isSpaceChar(static_cast<unsigned char>(ch))) {
                result.push_back(ch);
            }
        }
        return result;
    }

    bool ParseHeader::extractNormalizedBracketBody(std::string_view line, std::string& outNormalized) {
        const std::string trimmedLine = trimAllWhitespace(line);

        if (trimmedLine.size() < 2 || trimmedLine.front() != '[' || trimmedLine.back() != ']') {
            return false;
        }

        const std::string inner = toLowerAscii(trimAllWhitespace(
            std::string_view(trimmedLine).substr(1, trimmedLine.size() - 2)
        ));

        if (inner.empty()) {
            return false;
        }

        if (inner == "end") {
            outNormalized = "end";
            return true;
        }

        if (inner.front() == '.' || inner.back() == '.') {
            return false;
        }

        if (inner.find("..") != std::string::npos) {
            return false;
        }

        outNormalized = inner;
        return true;
    }

    Model::HeaderResult ParseHeader::parseLine(std::string_view line) const {
        std::string normalized;
        if (!extractNormalizedBracketBody(line, normalized)) {
            return {Model::HeaderKind::Invalid, {}};
        }

        if (normalized == "end") {
            return {Model::HeaderKind::Closing, {}};
        }

        const std::string_view lastSeg = extractLastSegment(normalized);
        if (lastSeg.empty()) {
            return {Model::HeaderKind::Invalid, {}};
        }

        return {Model::HeaderKind::Opening, std::string(lastSeg)};
    }

    std::string_view ParseHeader::extractLastSegment(std::string_view normalizedPath) {
        const std::size_t lastDot = normalizedPath.find_last_of('.');
        if (lastDot == std::string_view::npos) {
            return normalizedPath;
        }
        return normalizedPath.substr(lastDot + 1);
    }
} 