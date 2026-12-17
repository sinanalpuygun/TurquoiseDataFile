#include "parser.hpp"

#include <cctype>
#include <cstddef>
#include <string>
#include <utility>

namespace TQDF::Parse {

namespace {

std::string_view trimView(std::string_view sv) noexcept {
    std::size_t start = 0;
    while (start < sv.size() && std::isspace(static_cast<unsigned char>(sv[start])) != 0) {
        ++start;
    }

    std::size_t end = sv.size();
    while (end > start && std::isspace(static_cast<unsigned char>(sv[end - 1])) != 0) {
        --end;
    }

    return sv.substr(start, end - start);
}
std::string toLowerAscii(std::string_view sv) {
    std::string out;
    out.reserve(sv.size());
    for (char ch : sv) {
        out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
    }
    return out;
}

} // namespace

Parser::Parser(Guard::GarbageCollector& gc) : gc_(gc) {
    reset();
}

void Parser::reset() {
    multiComment_.reset();
    lastError_.reset();
    sectionsByPath_.clear();
    sectionPathsByNode_.clear();
    sectionStack_.clear();
    rootPin_.reset();

    rootSection_ = gc_.create<Data::Node>(Data::ValueKind::Section);
    rootPin_.emplace(gc_.roots(), rootSection_);
    currentSection_ = rootSection_;
    sectionsByPath_[""] = rootSection_;
    sectionPathsByNode_[rootSection_] = "";
}

void Parser::setError(std::size_t lineNumber, std::string msg) {
    if (!lastError_.has_value()) {
        lastError_ = Model::ParseError{lineNumber, std::move(msg)};
    }
}

Data::Node* Parser::getOrCreateSectionPath(const std::vector<std::string>& segments) {
    Data::Node* parent = rootSection_;
    std::string accumPath;

    for (const std::string& seg : segments) {
        const std::string normSeg = toLowerAscii(seg);
        if (!accumPath.empty()) {
            accumPath.push_back('.');
        }
        accumPath += seg;

        auto found = sectionsByPath_.find(accumPath);
        if (found != sectionsByPath_.end()) {
            parent = found->second;
            continue;
        }

        auto* newSec = gc_.create<Data::Node>(Data::ValueKind::Section);
        parent->add_child_section(gc_, newSec);
        sectionsByPath_[accumPath] = newSec;
        sectionPathsByNode_[newSec] = accumPath;
        parent = newSec;
    }

    return parent;
}

bool Parser::handleFieldLine(std::string_view trimmedLine, std::size_t lineNumber) {
    if (currentSection_ == nullptr || currentSection_ == rootSection_) {
        setError(lineNumber, "Alan tanimi bir [header] blogu icinde olmalidir.");
        return false;
    }

    const std::size_t colonPos = trimmedLine.find(':');
    if (colonPos == std::string_view::npos) {
        setError(lineNumber, "Gecersiz alan satiri (':' bekleniyor): " + std::string(trimmedLine));
        return false;
    }

    const std::string_view lhs = trimView(trimmedLine.substr(0, colonPos));
    const std::string_view rhs = trimView(trimmedLine.substr(colonPos + 1));

    const auto lhsSpec = typeRegistry_.parseLhs(lhs);
    if (!lhsSpec.error.empty()) {
        setError(lineNumber, lhsSpec.error);
        return false;
    }

    if (lhsSpec.key.empty()) {
        setError(lineNumber, "Anahtar adi bos olamaz.");
        return false;
    }

    const auto parsedValue = typeRegistry_.parseWithType(lhsSpec.explicitType, rhs, gc_);
    if (!parsedValue.ok || parsedValue.node == nullptr) {
        setError(
            lineNumber,
            parsedValue.error.empty() ? "Deger ayrıştırılamadi." : parsedValue.error
        );
        return false;
    }

    currentSection_->set_field(gc_, lhsSpec.key, parsedValue.node);
    return true;
}

bool Parser::parseLine(std::string_view rawLine, std::size_t lineNumber) {
    if (lastError_.has_value()) {
        return false;
    }

    const Model::MultiCommentResult multiRes = multiComment_.stripMultiLineComment(rawLine);
    if (multiRes.skippedEntireLine) {
        return true;
    }

    const Model::SingleCommentResult singleRes = singleComment_.stripSingleLineComment(multiRes.cleanedLine);
    const std::string_view trimmed = trimView(singleRes.cleanedLine);
    if (trimmed.empty()) {
        return true;
    }

    if (trimmed.front() == '[') {
        const Model::SubHeaderResult subRes = subHeaderParser_.parseLine(trimmed);
        if (subRes.kind == Model::HeaderKind::Closing) {
            if (sectionStack_.empty()) {
                setError(lineNumber, "Acilmamis kapsam icin [end] kullanildi.");
                return false;
            }
            sectionStack_.pop_back();
            currentSection_ = sectionStack_.empty() ? rootSection_ : sectionStack_.back();
            return true;
        }

        if (subRes.kind == Model::HeaderKind::Opening) {
            const Model::HeaderResult hdrRes = headerParser_.parseLine(trimmed);
            (void)hdrRes;

            Data::Node* targetSec = getOrCreateSectionPath(subRes.segments);
            sectionStack_.push_back(targetSec);
            currentSection_ = targetSec;
            return true;
        }

        if (trimmed.find(':') == std::string_view::npos) {
            setError(lineNumber, "Gecersiz baslik satiri: " + std::string(trimmed));
            return false;
        }
    }

    return handleFieldLine(trimmed, lineNumber);
}

Model::ParseResult Parser::parseText(std::string_view source) {
    reset();

    std::size_t lineNumber = 1;
    std::size_t start = 0;

    while (start <= source.size()) {
        const std::size_t newlinePos = source.find('\n', start);
        std::string_view line = (newlinePos == std::string_view::npos)
            ? source.substr(start)
            : source.substr(start, newlinePos - start);

        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);
        }

        if (!parseLine(line, lineNumber)) {
            return Model::ParseResult{false, rootSection_, lastError_};
        }

        if (newlinePos == std::string_view::npos) {
            break;
        }
        start = newlinePos + 1;
        ++lineNumber;
    }

    if (multiComment_.isInBlockComment()) {
        setError(lineNumber, "Kapanmamis #* blok yorumu bulundu.");
        return Model::ParseResult{false, rootSection_, lastError_};
    }

    if (!sectionStack_.empty()) {
        setError(lineNumber, "Kapanmamis [header] blogu bulundu.");
        return Model::ParseResult{false, rootSection_, lastError_};
    }

    gc_.step();
    return Model::ParseResult{true, rootSection_, std::nullopt};
}

} 