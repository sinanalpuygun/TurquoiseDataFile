#include "parser.hpp"
#include "type_mdl_code.hpp"
#include "template.hpp"
#include <cctype>
#include <cstddef>
#include <string>
#include <string_view>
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

std::string_view stripTrailingComma(std::string_view sv) noexcept {
    std::string_view out = trimView(sv);
    if (!out.empty() && out.back() == ',') {
        out.remove_suffix(1);
        out = trimView(out);
    }
    return out;
}

std::string toLowerAscii(std::string_view sv) {
    std::string out;
    out.reserve(sv.size());
    for (char ch : sv) {
        out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
    }
    return out;
}

bool tryParseTypeCode(std::string_view typeName, TQDF::Type::Model::TypeCode& outCode) noexcept {
    using Code = TQDF::Type::Model::TypeCode;
    if (typeName == "str" || typeName == "string") {
        outCode = Code::String;
        return true;
    }
    if (typeName == "int" || typeName == "i64") {
        outCode = Code::Int;
        return true;
    }
    if (typeName == "float" || typeName == "f64" || typeName == "double") {
        outCode = Code::Float;
        return true;
    }
    if (typeName == "bool") {
        outCode = Code::Bool;
        return true;
    }
    if (typeName == "list") {
        outCode = Code::List;
        return true;
    }
    return false;
}

const Data::Node* findFieldNode(const Data::Node* section, std::string_view key) noexcept {
    if (section == nullptr) {
        return nullptr;
    }
    for (const auto& field : section->fields()) {
        if (field.key == key) {
            return static_cast<const Data::Node*>(field.value_node);
        }
    }
    return nullptr;
}

bool matchesExpectedType(std::string_view expectedType, Data::ValueKind kind) noexcept {
    const std::string lower = toLowerAscii(expectedType);
    if (lower == "str" || lower == "string") {
        return kind == Data::ValueKind::String;
    }
    if (lower == "int" || lower == "i64") {
        return kind == Data::ValueKind::Int;
    }
    if (lower == "float" || lower == "f64" || lower == "double") {
        return kind == Data::ValueKind::Float || kind == Data::ValueKind::Int;
    }
    if (lower == "bool") {
        return kind == Data::ValueKind::Bool;
    }
    if (lower == "list") {
        return kind == Data::ValueKind::List;
    }
    return true;
}

bool isDescendantPath(std::string_view path, std::string_view prefix) noexcept {
    if (prefix.empty() || path.size() <= prefix.size()) {
        return false;
    }
    return path.compare(0, prefix.size(), prefix) == 0 && path[prefix.size()] == '.';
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
    templateRulesBySection_.clear();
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

void Parser::recordTemplateRule(const std::string& sectionPath, const Model::TemplateFieldSpec& spec) {
    auto& rules = templateRulesBySection_[sectionPath];
    for (auto& existing : rules) {
        if (existing.name == spec.name) {
            existing.expectedType = spec.expectedType;
            if (spec.hasValue) {
                existing.hasValue = true;
                existing.rawValue = spec.rawValue;
            }
            return;
        }
    }
    rules.push_back(spec);
}

Data::Node* Parser::getOrCreateSectionPath(const std::vector<std::string>& segments) {
    Data::Node* parent = rootSection_;
    std::string accumPath;

    for (const std::string& seg : segments) {
        const std::string normSeg = toLowerAscii(seg);
        if (normSeg.empty()) {
            continue;
        }
        if (!accumPath.empty()) {
            accumPath.push_back('.');
        }
        accumPath += normSeg;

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

bool Parser::handleTemplateDirective(std::string_view trimmedLine, std::size_t lineNumber) {
    if (currentSection_ == nullptr || currentSection_ == rootSection_) {
        setError(lineNumber, "@t bildirimi bir [header] blogu icinde olmalidir.");
        return false;
    }

    const Model::TemplateDirectiveResult dirRes = ParseTemplate::parseDirective(trimmedLine, lineNumber);
    if (!dirRes.ok || !dirRes.spec.has_value()) {
        setError(
            lineNumber,
            dirRes.error.has_value() && !dirRes.error->message.empty()
                ? dirRes.error->message
                : "Gecersiz @t bildirimi."
        );
        return false;
    }

    const Model::TemplateFieldSpec& spec = *dirRes.spec;
    const std::string currentPath = sectionPathOf(currentSection_);
    recordTemplateRule(currentPath, spec);

    if (spec.hasValue) {
        TQDF::Type::Model::TypeCode typeCode{};
        if (!tryParseTypeCode(spec.expectedType, typeCode)) {
            setError(lineNumber, "Bilinmeyen @t tipi: " + spec.expectedType);
            return false;
        }

        const auto parsedValue = typeRegistry_.parseWithType(typeCode, spec.rawValue, gc_);
        if (!parsedValue.ok || parsedValue.node == nullptr) {
            setError(
                lineNumber,
                parsedValue.error.empty() ? "Deger ayristirilamadi." : parsedValue.error
            );
            return false;
        }
        currentSection_->set_field(gc_, spec.name, parsedValue.node);
        return true;
    }

    auto* nullNode = gc_.create<Data::Node>(Data::ValueKind::Null);
    currentSection_->set_field(gc_, spec.name, nullNode);
    return true;
}

bool Parser::handleFieldLine(std::string_view trimmedLine, std::size_t lineNumber) {
    if (currentSection_ == nullptr || currentSection_ == rootSection_) {
        setError(lineNumber, "Alan tanimi bir [header] blogu icinde olmalidir.");
        return false;
    }

    const std::string_view cleanedLine = stripTrailingComma(trimmedLine);
    if (ParseTemplate::isTemplateDirective(cleanedLine)) {
        return handleTemplateDirective(cleanedLine, lineNumber);
    }

    const std::size_t colonPos = cleanedLine.find(':');
    if (colonPos == std::string_view::npos) {
        setError(lineNumber, "Gecersiz alan satiri (':' bekleniyor): " + std::string(cleanedLine));
        return false;
    }

    const std::string_view lhs = trimView(cleanedLine.substr(0, colonPos));
    const std::string_view rhs = trimView(cleanedLine.substr(colonPos + 1));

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
            parsedValue.error.empty() ? "Deger ayristirilamadi." : parsedValue.error
        );
        return false;
    }

    currentSection_->set_field(gc_, lhsSpec.key, parsedValue.node);
    return true;
}

bool Parser::validateTemplates() {
    for (const auto& [sectionPath, sectionNode] : sectionsByPath_) {
        if (sectionNode == nullptr || sectionPath.empty()) {
            continue;
        }

        for (const auto& [tplPath, rules] : templateRulesBySection_) {
            if (!isDescendantPath(sectionPath, tplPath)) {
                continue;
            }

            for (const auto& rule : rules) {
                const Data::Node* fieldNode = findFieldNode(sectionNode, rule.name);
                if (fieldNode == nullptr) {
                    setError(
                        0,
                        "Eksik @t alani (" + tplPath + "): " + sectionPath + "." + rule.name
                    );
                    return false;
                }

                if (fieldNode->kind() == Data::ValueKind::Null && !rule.hasValue) {
                    continue;
                }

                if (!matchesExpectedType(rule.expectedType, fieldNode->kind())) {
                    setError(
                        0,
                        "Tip uyusmazligi (" + tplPath + "): " + sectionPath + "." + rule.name
                    );
                    return false;
                }
            }
        }
    }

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

        setError(lineNumber, "Gecersiz baslik satiri: " + std::string(trimmed));
        return false;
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

    if (!validateTemplates()) {
        return Model::ParseResult{false, rootSection_, lastError_};
    }

    gc_.step();
    return Model::ParseResult{true, rootSection_, std::nullopt};
}

} // namespace TQDF::Parse