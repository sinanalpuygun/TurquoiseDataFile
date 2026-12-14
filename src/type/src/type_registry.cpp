#include "type_registry.hpp"

#include <cctype>
#include <cstddef>
#include <string>
#include <string_view>

namespace TQDF::Type {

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

Model::TypeCode codeFromToken(std::string_view token, bool& matched) noexcept {
    matched = true;
    if (token == "bool") {
        return Model::TypeCode::Bool;
    }
    if (token == "int") {
        return Model::TypeCode::Int;
    }
    if (token == "float") {
        return Model::TypeCode::Float;
    }
    if (token == "string" || token == "str") {
        return Model::TypeCode::String;
    }
    if (token == "list") {
        return Model::TypeCode::List;
    }
    matched = false;
    return Model::TypeCode::Auto;
}

} // namespace

TypeRegistry::TypeRegistry() = default;

Model::KeyAndTypeSpec TypeRegistry::parseLhs(std::string_view lhs) {
    const std::string_view trimmed = trimView(lhs);
    if (trimmed.empty()) {
        return {Model::TypeCode::Auto, {}, "Sol taraf (anahtar/tip) bos olamaz."};
    }

    std::size_t sep = std::string_view::npos;
    for (std::size_t i = 0; i < trimmed.size(); ++i) {
        if (std::isspace(static_cast<unsigned char>(trimmed[i])) != 0) {
            sep = i;
            break;
        }
    }

    if (sep == std::string_view::npos) {
        return {Model::TypeCode::Auto, std::string(trimmed), {}};
    }

    const std::string_view firstToken = trimmed.substr(0, sep);
    const std::string_view rest = trimView(trimmed.substr(sep + 1));

    if (rest.empty()) {
        return {Model::TypeCode::Auto, {}, "Tip tanimindan sonra anahtar adi eksik."};
    }

    bool matchedType = false;
    const Model::TypeCode code = codeFromToken(firstToken, matchedType);
    if (matchedType) {
        for (char ch : rest) {
            if (std::isspace(static_cast<unsigned char>(ch)) != 0) {
                return {code, {}, "Anahtar adinda gecersiz bosluk karakteri var."};
            }
        }
        return {code, std::string(rest), {}};
    }

    return {Model::TypeCode::Auto, std::string(trimmed), {}};
}

const Parse::TypeParser* TypeRegistry::findParser(Model::TypeCode code) const noexcept {
    switch (code) {
        case Model::TypeCode::Bool:
            return &boolParser_;
        case Model::TypeCode::Int:
            return &intParser_;
        case Model::TypeCode::Float:
            return &floatParser_;
        case Model::TypeCode::String:
            return &stringParser_;
        case Model::TypeCode::List:
            return &listParser_;
        case Model::TypeCode::Auto:
        default:
            return nullptr;
    }
}

Parse::Model::TypeParseOutput TypeRegistry::parseWithType(
    Model::TypeCode code,
    std::string_view rawValue,
    Guard::GarbageCollector& gc
) const {
    if (code != Model::TypeCode::Auto) {
        const Parse::TypeParser* parser = findParser(code);
        if (parser == nullptr) {
            return {false, nullptr, "Desteklenmeyen tip kodu."};
        }
        return parser->parse(rawValue, gc);
    }

    const std::string_view trimmed = trimView(rawValue);
    if (trimmed.empty()) {
        return {false, nullptr, "Bos deger ifadesi."};
    }

    if (trimmed.front() == '[') {
        return listParser_.parse(trimmed, gc);
    }

    if (auto boolRes = boolParser_.parse(trimmed, gc); boolRes.ok) {
        return boolRes;
    }

    if (auto intRes = intParser_.parse(trimmed, gc); intRes.ok) {
        return intRes;
    }

    if (auto floatRes = floatParser_.parse(trimmed, gc); floatRes.ok) {
        return floatRes;
    }

    return stringParser_.parse(trimmed, gc);
}

Parse::Model::TypeParseOutput TypeRegistry::parseElement(
    std::string_view rawElement,
    Guard::GarbageCollector& gc
) const {
    const std::string_view elem = trimView(rawElement);
    const std::size_t colonPos = elem.find(':');

    if (colonPos == std::string_view::npos) {
        return parseWithType(Model::TypeCode::Auto, elem, gc);
    }

    const std::string_view typeTag = trimView(elem.substr(0, colonPos));
    const std::string_view elemVal = trimView(elem.substr(colonPos + 1));

    bool matched = false;
    const Model::TypeCode code = codeFromToken(typeTag, matched);
    if (!matched) {
        return {false, nullptr, "Bilinmeyen tip kodu: " + std::string(typeTag)};
    }

    return parseWithType(code, elemVal, gc);
}

} 