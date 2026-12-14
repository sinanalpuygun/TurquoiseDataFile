#include "type_string.hpp"
#include "value_node.hpp"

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

bool unquoteAndUnescape(std::string_view raw, std::string& out, std::string& outError) {
    out.clear();

    if (raw.size() >= 2 &&
        ((raw.front() == '"' && raw.back() == '"') || (raw.front() == '\'' && raw.back() == '\''))) {
        const char quoteChar = raw.front();
        const std::string_view inner = raw.substr(1, raw.size() - 2);
        out.reserve(inner.size());

        for (std::size_t i = 0; i < inner.size(); ++i) {
            const char ch = inner[i];
            if (ch == '\\') {
                if (i + 1 >= inner.size()) {
                    outError = "String icinde yarim kalmis kacis karakteri ('\\').";
                    return false;
                }
                const char next = inner[++i];
                switch (next) {
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    case '\\': out.push_back('\\'); break;
                    case '"': out.push_back('"'); break;
                    case '\'': out.push_back('\''); break;
                    default:
                        out.push_back('\\');
                        out.push_back(next);
                        break;
                }
            } else {
                if (ch == quoteChar) {
                    outError = "String icinde kacirilmamis tirnak isareti var.";
                    return false;
                }
                out.push_back(ch);
            }
        }
        return true;
    }

    out.assign(raw);
    return true;
}

} // namespace

Parse::Model::TypeParseOutput TypeString::parse(
    std::string_view rawValue,
    Guard::GarbageCollector& gc
) const {
    const std::string_view trimmed = trimView(rawValue);
    if (trimmed.empty()) {
        return {false, nullptr, "String degeri bos olamaz."};
    }

    std::string parsedValue;
    std::string err;
    if (!unquoteAndUnescape(trimmed, parsedValue, err)) {
        return {false, nullptr, std::move(err)};
    }

    return {true, gc.create<Data::Node>(std::move(parsedValue)), {}};
}

} // namespace TQDF::Type