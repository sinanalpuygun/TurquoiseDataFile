#include "io_tqd_to_json.hpp"


#include <cstddef>
#include <iomanip>
#include <map>
#include <sstream>
#include <string>
#include <string_view>
#include "value_node.hpp"
#include <vector>

namespace TQDF::IO {

namespace {

struct JsonTreeNode {
    std::map<std::string, const Data::Node*> fields{};
    std::map<std::string, JsonTreeNode> children{};
};

std::vector<std::string> splitPath(std::string_view path) {
    std::vector<std::string> parts;
    std::size_t start = 0;

    while (start <= path.size()) {
        const std::size_t dotPos = path.find('.', start);
        if (dotPos == std::string_view::npos) {
            parts.emplace_back(path.substr(start));
            break;
        }
        parts.emplace_back(path.substr(start, dotPos - start));
        start = dotPos + 1;
    }

    return parts;
}

std::string escapeJsonString(std::string_view input) {
    std::ostringstream oss;
    oss << '"';
    for (const char ch : input) {
        switch (ch) {
            case '"': oss << "\\\""; break;
            case '\\': oss << "\\\\"; break;
            case '\b': oss << "\\b"; break;
            case '\f': oss << "\\f"; break;
            case '\n': oss << "\\n"; break;
            case '\r': oss << "\\r"; break;
            case '\t': oss << "\\t"; break;
            default:
                if (static_cast<unsigned char>(ch) < 0x20) {
                    oss << "\\u"
                        << std::hex << std::setfill('0') << std::setw(4)
                        << static_cast<int>(static_cast<unsigned char>(ch))
                        << std::dec;
                } else {
                    oss << ch;
                }
                break;
        }
    }
    oss << '"';
    return oss.str();
}

std::string serializeJsonValue(const Data::Node* node) {
    if (node == nullptr) {
        return "null";
    }

    switch (node->kind()) {
        case Data::ValueKind::Null:
            return "null";
        case Data::ValueKind::Bool:
            return node->as_bool() ? "true" : "false";
        case Data::ValueKind::Int:
            return std::to_string(node->as_int());
        case Data::ValueKind::Float: {
            std::ostringstream oss;
            oss << node->as_float();
            return oss.str();
        }
        case Data::ValueKind::String:
            return escapeJsonString(node->as_string());
        case Data::ValueKind::List: {
            std::ostringstream oss;
            oss << '[';
            const auto& items = node->items();
            for (std::size_t i = 0; i < items.size(); ++i) {
                if (i > 0) {
                    oss << ", ";
                }
                oss << serializeJsonValue(items[i]);
            }
            oss << ']';
            return oss.str();
        }
        case Data::ValueKind::Section:
            return "{}";
    }

    return "null";
}

void writeJsonObject(
    std::ostringstream& oss,
    const JsonTreeNode& node,
    int depth,
    int indentWidth
) {
    const int step = (indentWidth > 0) ? indentWidth : 2;
    const std::string itemIndent(static_cast<std::size_t>(depth + 1) * static_cast<std::size_t>(step), ' ');
    const std::string closeIndent(static_cast<std::size_t>(depth) * static_cast<std::size_t>(step), ' ');

    oss << "{\n";

    std::size_t totalEntries = node.fields.size() + node.children.size();
    std::size_t written = 0;

    for (const auto& [key, valNode] : node.fields) {
        oss << itemIndent << escapeJsonString(key) << ": " << serializeJsonValue(valNode);
        ++written;
        if (written < totalEntries) {
            oss << ',';
        }
        oss << '\n';
    }

    for (const auto& [childKey, childNode] : node.children) {
        oss << itemIndent << escapeJsonString(childKey) << ": ";
        writeJsonObject(oss, childNode, depth + 1, step);
        ++written;
        if (written < totalEntries) {
            oss << ',';
        }
        oss << '\n';
    }

    oss << closeIndent << "}";
}

} // namespace

std::string tqdfToJson(const DocumentMap& sections, int indentWidth) {
    JsonTreeNode root;

    for (const auto& [sectionPath, entry] : sections) {
        const auto parts = splitPath(sectionPath);
        JsonTreeNode* cursor = &root;

        for (const auto& part : parts) {
            if (!part.empty()) {
                cursor = &cursor->children[part];
            }
        }

        for (const auto& [key, valPtr] : entry.fields) {
            cursor->fields[key] = static_cast<const Data::Node*>(valPtr);
        }
    }

    std::ostringstream oss;
    writeJsonObject(oss, root, 0, indentWidth);
    oss << '\n';
    return oss.str();
}

} 