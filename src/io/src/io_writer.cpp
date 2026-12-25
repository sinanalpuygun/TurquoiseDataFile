#include "io_writer.hpp"


#include <cstddef>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace TQDF::IO {
    

    namespace {
        std::string cleanRawValue(std::string_view sv) {
            std::string out;
            out.reserve(sv.size());

            for (unsigned char ch : sv) {
                if (ch == '\0' || ch < 0x20 || ch == 0x7F) {
                    continue;
                }
                out.push_back(static_cast<char>(ch));
            }

            while (!out.empty() &&
                (out.back() == ' ' || out.back() == '\t' || out.back() == '\r' || out.back() == '\n')) {
                out.pop_back();
            }

            std::size_t start = 0;
            while (start < out.size() && (out[start] == ' ' || out[start] == '\t')) {
                ++start;
            }

            return out.substr(start);
        }
        std::string escapeString(std::string_view input) {
            std::string out;
            out.reserve(input.size());
            for (char ch : input) {
                switch (ch) {
                    case '\\': out += "\\\\"; break;
                    case '"':  out += "\\\""; break;
                    case '\n': out += "\\n";  break;
                    case '\r': out += "\\r";  break;
                    case '\t': out += "\\t";  break;
                    default:   out.push_back(ch); break;
                }
            }
            return out;
        }

        const char* explicitTypePrefix(Data::ValueKind kind) noexcept {
            switch (kind) {
                case Data::ValueKind::Bool:   return "bool ";
                case Data::ValueKind::Int:    return "int ";
                case Data::ValueKind::Float:  return "float ";
                case Data::ValueKind::String: return "string ";
                case Data::ValueKind::List:   return "list ";
                case Data::ValueKind::Null:
                case Data::ValueKind::Section:
                default:                      return "";
            }
        }

       void appendTqdfValue(const Data::Node* node, std::ostringstream& out) {
            if (node == nullptr) {
                out << "\"\"";
                return;
            }

            switch (node->kind()) {
                case Data::ValueKind::Null:
                    out << "null";
                    break;
                case Data::ValueKind::Bool:
                    out << (node->as_bool() ? "true" : "false");
                    break;
                case Data::ValueKind::Int:
                    out << node->as_int();
                    break;
                case Data::ValueKind::Float: {
                    const double v = node->as_float();
                    std::ostringstream fss;
                    fss << v;
                    std::string s = fss.str();
                    if (s.find('.') == std::string::npos &&
                        s.find('e') == std::string::npos &&
                        s.find('E') == std::string::npos) {
                        s += ".0";
                    }
                    out << s;
                    break;
                }
                case Data::ValueKind::String:
                    out << '"' << escapeString(node->as_string()) << '"';
                    break;
                case Data::ValueKind::List: {
                    out << '[';
                    const auto& items = node->items();
                    for (std::size_t i = 0; i < items.size(); ++i) {
                        if (i > 0) {
                            out << ", ";
                        }
                        appendTqdfValue(static_cast<const Data::Node*>(items[i]), out);
                    }
                    out << ']';
                    break;
                }
                case Data::ValueKind::Section:
                    break;
            }
        }

        std::string nodeToFlatString(const Data::Node* node, bool includeTypeTag) {
            std::ostringstream oss;
            if (node == nullptr) {
                return includeTypeTag ? "null [null]" : "null";
            }

            appendTqdfValue(node, oss);
            if (includeTypeTag) {
                switch (node->kind()) {
                    case Data::ValueKind::Null:    oss << " [null]"; break;
                    case Data::ValueKind::Bool:    oss << " [bool]"; break;
                    case Data::ValueKind::Int:     oss << " [int]"; break;
                    case Data::ValueKind::Float:   oss << " [float]"; break;
                    case Data::ValueKind::String:  oss << " [string]"; break;
                    case Data::ValueKind::List:    oss << " [list]"; break;
                    case Data::ValueKind::Section: oss << " [section]"; break;
                }
            }
            return oss.str();
        }

        void appendJsonValue(const Data::Node* node, std::ostringstream& out, int indentStep, int depth) {
            if (node == nullptr) {
                out << "null";
                return;
            }

            switch (node->kind()) {
                case Data::ValueKind::Null:
                    out << "null";
                    break;
                case Data::ValueKind::Bool:
                    out << (node->as_bool() ? "true" : "false");
                    break;
                case Data::ValueKind::Int:
                    out << node->as_int();
                    break;
                case Data::ValueKind::Float:
                    out << node->as_float();
                    break;
                case Data::ValueKind::String:
                    out << '"' << escapeString(node->as_string()) << '"';
                    break;
                case Data::ValueKind::List: {
                    const auto& items = node->items();
                    out << '[';
                    for (std::size_t i = 0; i < items.size(); ++i) {
                        if (i > 0) {
                            out << ", ";
                        }
                        appendJsonValue(static_cast<const Data::Node*>(items[i]), out, indentStep, depth + 1);
                    }
                    out << ']';
                    break;
                }
                case Data::ValueKind::Section:
                    out << "{}";
                    break;
            }
        }

        struct JsonTreeNode {
            std::map<std::string, JsonTreeNode> children{};
            FieldMap fields{};
        };

        std::vector<std::string> splitDotPath(std::string_view path) {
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

        void writeJsonObject(
            const JsonTreeNode& tree,
            std::ostringstream& out,
            int indentStep,
            int depth
        ) {
            const std::string pad(static_cast<std::size_t>(depth * indentStep), ' ');
            const std::string childPad(static_cast<std::size_t>((depth + 1) * indentStep), ' ');

            out << "{\n";
            bool hasPrev = false;

            for (const auto& [key, valNode] : tree.fields) {
                if (hasPrev) {
                    out << ",\n";
                }
                hasPrev = true;
                out << childPad << '"' << escapeString(key) << "\": ";
                appendJsonValue(valNode, out, indentStep, depth + 1);
            }

            for (const auto& [childName, childTree] : tree.children) {
                if (hasPrev) {
                    out << ",\n";
                }
                hasPrev = true;
                out << childPad << '"' << escapeString(childName) << "\": ";
                writeJsonObject(childTree, out, indentStep, depth + 1);
            }

            out << '\n' << pad << '}';
        }

        bool writeRawTextFile(std::string_view filePath, const std::string& content, std::string* outError) {
            std::ofstream ofs{std::string(filePath), std::ios::trunc};
            if (!ofs.is_open()) {
                if (outError != nullptr) {
                    *outError = "Dosya acilamadi: " + std::string(filePath);
                }
                return false;
            }

            ofs << content;
            if (!ofs.good()) {
                if (outError != nullptr) {
                    *outError = "Dosyaya yazma hatasi: " + std::string(filePath);
                }
                return false;
            }

            return true;
        }

    } // namespace

    std::string normalizeTqdfPath(std::string_view filePath) {
        constexpr std::string_view ext = ".tqd";
        std::string result(filePath);
        if (result.size() < ext.size() ||
            result.compare(result.size() - ext.size(), ext.size(), ext) != 0) {
            result += ext;
        }
        return result;
    }

    FlatStringMap toMap(const DocumentMap& sections, bool includeTypeTag) {
        FlatStringMap flat;
        for (const auto& [sectionPath, entry] : sections) {
            for (const auto& [key, valNode] : entry.fields) {
                const std::string fullKey = sectionPath.empty()
                    ? key
                    : (sectionPath + "." + key);
                flat[fullKey] = nodeToFlatString(valNode, includeTypeTag);
            }
        }
        return flat;
    }

    std::string toJson(const DocumentMap& sections, int indentStep) {
        JsonTreeNode root;

        for (const auto& [sectionPath, entry] : sections) {
            const auto parts = splitDotPath(sectionPath);
            JsonTreeNode* cursor = &root;
            for (const auto& seg : parts) {
                if (!seg.empty()) {
                    cursor = &cursor->children[seg];
                }
            }
            for (const auto& [key, valNode] : entry.fields) {
                cursor->fields[key] = valNode;
            }
        }

        std::ostringstream out;
        writeJsonObject(root, out, indentStep, 0);
        out << '\n';
        return out.str();
    }

    std::string formatInclude(std::string_view includedPath, bool useAtDirective) {
        const std::string normalized = normalizeTqdfPath(includedPath);
        if (useAtDirective) {
            return "@include \"" + escapeString(normalized) + "\"";
        }
        return "include: \"" + escapeString(normalized) + "\"";
    }

    std::string serializeTqdf(const DocumentMap& sections, bool writeExplicitTypes) {
        std::ostringstream out;

        for (const auto& [headerPath, entry] : sections) {
            out << '[' << headerPath << "]\n";

            std::vector<std::string> lines;
            lines.reserve(entry.templates.size() + entry.fields.size());

            for (const auto& tpl : entry.templates) {
                std::ostringstream line;
                line << "    @t";
                if (!tpl.expectedType.empty()) {
                    line << ' ' << tpl.expectedType;
                }
                line << ' ' << tpl.name;
                if (tpl.hasValue) {
                    const std::string cleaned = cleanRawValue(tpl.rawValue);
                    if (!cleaned.empty()) {
                        line << ": " << cleaned;
                    }
                }
                lines.push_back(line.str());
            }

            for (const auto& [key, valNode] : entry.fields) {
                const char* typePrefix = writeExplicitTypes && valNode != nullptr
                    ? explicitTypePrefix(valNode->kind())
                    : "";
                std::ostringstream line;
                line << "    " << typePrefix << key << ": ";
                appendTqdfValue(valNode, line);
                lines.push_back(line.str());
            }

            for (std::size_t i = 0; i < lines.size(); ++i) {
                out << lines[i];
                if (i + 1 < lines.size()) {
                    out << ',';
                }
                out << '\n';
            }

            out << "[end]\n\n";
        }

        return out.str();
    }

    bool writeTqdfFile(
        std::string_view filePath,
        const DocumentMap& sections,
        std::string* outError,
        bool writeExplicitTypes
    ) {
        const std::string targetPath = normalizeTqdfPath(filePath);
        return writeRawTextFile(targetPath, serializeTqdf(sections, writeExplicitTypes), outError);
    }

    bool exportDocument(
        std::string_view filePath,
        const DocumentMap& sections,
        ExportFormat format,
        std::string* outError
    ) {
        if (format == ExportFormat::Json) {
            std::string jsonPath(filePath);
            constexpr std::string_view jsonExt = ".json";
            if (jsonPath.size() < jsonExt.size() ||
                jsonPath.compare(jsonPath.size() - jsonExt.size(), jsonExt.size(), jsonExt) != 0) {
                jsonPath += jsonExt;
            }
            return writeRawTextFile(jsonPath, toJson(sections), outError);
        }

        return writeTqdfFile(filePath, sections, outError, false);
    }

} // namespace TQDF::IO