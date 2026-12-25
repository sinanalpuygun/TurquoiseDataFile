#include "template.hpp"

#include <cctype>
#include <cstddef>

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

bool hasWhitespace(std::string_view sv) noexcept {
    for (char ch : sv) {
        if (std::isspace(static_cast<unsigned char>(ch)) != 0) {
            return true;
        }
    }
    return false;
}

Model::TemplateDirectiveResult makeError(std::size_t lineNumber, std::string message) {
    return Model::TemplateDirectiveResult{
        false,
        std::nullopt,
        Model::ParseError{lineNumber, std::move(message)}
    };
}

} // namespace

bool ParseTemplate::isTemplateDirective(std::string_view trimmedLine) noexcept {
    if (trimmedLine.size() < 2 || trimmedLine.substr(0, 2) != "@t") {
        return false;
    }
    return trimmedLine.size() == 2 || std::isspace(static_cast<unsigned char>(trimmedLine[2])) != 0;
}

Model::TemplateDirectiveResult ParseTemplate::parseDirective(
    std::string_view trimmedLine,
    std::size_t lineNumber
) {
    if (!isTemplateDirective(trimmedLine)) {
        return makeError(lineNumber, "Gecersiz @t bildirimi.");
    }

    std::string_view body = trimView(trimmedLine.substr(2));
    if (!body.empty() && body.back() == ',') {
        body.remove_suffix(1);
        body = trimView(body);
    }

    if (body.empty()) {
        return makeError(lineNumber, "@t bildirimi bos olamaz.");
    }

    Model::TemplateFieldSpec spec{};
    const std::size_t colonPos = body.find(':');

    std::string_view declPart = body;
    if (colonPos != std::string_view::npos) {
        declPart = trimView(body.substr(0, colonPos));
        spec.rawValue = trimView(body.substr(colonPos + 1));
        spec.hasValue = !spec.rawValue.empty();
    }

    // Tokenlari ayir: [tip] isim (tip yoksa varsayilan str)
    std::size_t i = 0;
    while (i < declPart.size() && std::isspace(static_cast<unsigned char>(declPart[i])) == 0) {
        ++i;
    }
    const std::string_view tok1 = declPart.substr(0, i);

    while (i < declPart.size() && std::isspace(static_cast<unsigned char>(declPart[i])) != 0) {
        ++i;
    }
    const std::string_view rest = (i < declPart.size()) ? trimView(declPart.substr(i)) : std::string_view{};

    if (tok1.empty()) {
        return makeError(lineNumber, "@t alan adi eksik.");
    }

    if (rest.empty()) {
        spec.name = std::string(tok1);
        spec.expectedType = "str";
    } else {
        if (hasWhitespace(rest)) {
            return makeError(lineNumber, "@t bildiriminde fazla token var.");
        }
        spec.expectedType = toLowerAscii(tok1);
        spec.name = std::string(rest);
    }

    return Model::TemplateDirectiveResult{true, spec, std::nullopt};
}

} // namespace TQDF::Parse