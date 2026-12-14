#include "type_bool.hpp"
#include "value_node.hpp"

#include <algorithm>
#include <cctype>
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

std::string toLowerAscii(std::string_view sv) {
    std::string out(sv);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return out;
}

} // namespace

Parse::Model::TypeParseOutput TypeBool::parse(
    std::string_view rawValue,
    Guard::GarbageCollector& gc
) const {
    const std::string_view trimmed = trimView(rawValue);
    if (trimmed.empty()) {
        return {false, nullptr, "Bool degeri bos olamaz."};
    }

    const std::string lower = toLowerAscii(trimmed);
    if (lower == "true") {
        return {true, gc.create<Data::Node>(true), {}};
    }
    if (lower == "false") {
        return {true, gc.create<Data::Node>(false), {}};
    }

    return {false, nullptr, "Gecersiz bool degeri: " + std::string(trimmed)};
}

}