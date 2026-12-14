#include "type_float.hpp"
#include "value_node.hpp"

#include <cctype>
#include <cstdlib>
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

} // namespace

Parse::Model::TypeParseOutput TypeFloat::parse(
    std::string_view rawValue,
    Guard::GarbageCollector& gc
) const {
    const std::string_view trimmed = trimView(rawValue);
    if (trimmed.empty()) {
        return {false, nullptr, "Float degeri bos olamaz."};
    }

    std::string buffer(trimmed);
    char* endPtr = nullptr;
    const double value = std::strtod(buffer.c_str(), &endPtr);

    if (endPtr == buffer.c_str() || *endPtr != '\0') {
        return {false, nullptr, "Gecersiz float degeri: " + buffer};
    }

    return {true, gc.create<Data::Node>(value), {}};
}

} // namespace TQDF::Type