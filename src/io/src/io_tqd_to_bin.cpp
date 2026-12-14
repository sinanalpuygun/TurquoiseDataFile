#include "io_tqd_to_bin.hpp"
#include "value_node.hpp"

#include <cstdint>
#include <fstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace TQDF::IO {

namespace {

constexpr char kMagic[8] = {'T', 'Q', 'D', 'F', 'B', 'I', 'N', '1'};
constexpr std::uint32_t kFormatVersion = 2U;

struct StringPool {
    std::vector<std::string_view> entries;
    std::unordered_map<std::string_view, std::uint32_t> indexByView;

    std::uint32_t intern(std::string_view str) {
        const auto it = indexByView.find(str);
        if (it != indexByView.end()) {
            return it->second;
        }
        const auto id = static_cast<std::uint32_t>(entries.size());
        entries.push_back(str);
        indexByView.emplace(str, id);
        return id;
    }
};

template <typename T>
void appendPod(std::vector<std::uint8_t>& buf, T value) {
    const auto* bytes = reinterpret_cast<const std::uint8_t*>(&value);
    buf.insert(buf.end(), bytes, bytes + sizeof(T));
}

void appendRawString(std::vector<std::uint8_t>& buf, std::string_view str) {
    appendPod<std::uint32_t>(buf, static_cast<std::uint32_t>(str.size()));
    const auto* bytes = reinterpret_cast<const std::uint8_t*>(str.data());
    buf.insert(buf.end(), bytes, bytes + str.size());
}

void collectStringsFromNode(const Data::Node* node, StringPool& pool) {
    const Data::ValueKind kind = (node != nullptr) ? node->kind() : Data::ValueKind::Null;
    if (kind == Data::ValueKind::String) {
        (void)pool.intern(node->as_string());
    } else if (kind == Data::ValueKind::List) {
        for (const Data::Node* item : node->items()) {
            collectStringsFromNode(item, pool);
        }
    }
}

void appendNode(std::vector<std::uint8_t>& buf, const Data::Node* node, const StringPool& pool) {
    const Data::ValueKind kind = (node != nullptr) ? node->kind() : Data::ValueKind::Null;
    appendPod<std::uint8_t>(buf, static_cast<std::uint8_t>(kind));

    switch (kind) {
        case Data::ValueKind::Null:
        case Data::ValueKind::Section:
            break;
        case Data::ValueKind::Bool:
            appendPod<std::uint8_t>(buf, static_cast<std::uint8_t>(node->as_bool() ? 1U : 0U));
            break;
        case Data::ValueKind::Int:
            appendPod<std::int64_t>(buf, node->as_int());
            break;
        case Data::ValueKind::Float:
            appendPod<double>(buf, node->as_float());
            break;
        case Data::ValueKind::String: {
            const std::uint32_t strId = pool.indexByView.at(node->as_string());
            appendPod<std::uint32_t>(buf, strId);
            break;
        }
        case Data::ValueKind::List: {
            const auto& items = node->items();
            appendPod<std::uint32_t>(buf, static_cast<std::uint32_t>(items.size()));
            for (const Data::Node* item : items) {
                appendNode(buf, item, pool);
            }
            break;
        }
    }
}

} // namespace

std::vector<std::uint8_t> tqdfToBin(const DocumentMap& sections) {
    StringPool pool;
    pool.entries.reserve(sections.size() * 4);
    pool.indexByView.reserve(sections.size() * 4);

    for (const auto& [sectionPath, entry] : sections) {
        (void)pool.intern(sectionPath);
        for (const auto& [key, valPtr] : entry.fields) {
            (void)pool.intern(key);
            collectStringsFromNode(static_cast<const Data::Node*>(valPtr), pool);
        }
    }

    std::vector<std::uint8_t> buf;
    buf.reserve(256 + pool.entries.size() * 8);

    buf.insert(buf.end(), kMagic, kMagic + sizeof(kMagic));
    appendPod<std::uint32_t>(buf, kFormatVersion);

    // String table
    appendPod<std::uint32_t>(buf, static_cast<std::uint32_t>(pool.entries.size()));
    for (std::string_view s : pool.entries) {
        appendRawString(buf, s);
    }

    // Sections
    appendPod<std::uint32_t>(buf, static_cast<std::uint32_t>(sections.size()));
    for (const auto& [sectionPath, entry] : sections) {
        appendPod<std::uint32_t>(buf, pool.indexByView.at(sectionPath));
        appendPod<std::uint32_t>(buf, static_cast<std::uint32_t>(entry.fields.size()));

        for (const auto& [key, valPtr] : entry.fields) {
            appendPod<std::uint32_t>(buf, pool.indexByView.at(key));
            appendNode(buf, static_cast<const Data::Node*>(valPtr), pool);
        }
    }

    return buf;
}

bool writeTqdfBinFile(
    std::string_view filePath,
    const DocumentMap& sections,
    std::string* outError
) {
    const std::string resolved = normalizeTqbPath(filePath);
    std::ofstream ofs{resolved, std::ios::binary | std::ios::trunc};
    if (!ofs.is_open()) {
        if (outError != nullptr) {
            *outError = "Binary dosya acilamadi: " + resolved;
        }
        return false;
    }

    const std::vector<std::uint8_t> bytes = tqdfToBin(sections);
    if (!bytes.empty()) {
        ofs.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    }

    if (!ofs.good()) {
        if (outError != nullptr) {
            *outError = "Binary dosya yazilirken hata olustu: " + resolved;
        }
        return false;
    }

    return true;
}

} // namespace TQDF::IO