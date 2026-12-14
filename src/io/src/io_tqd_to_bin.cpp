#include "io_tqd_to_bin.hpp"
#include "value_node.hpp"

#include <cstdint>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

namespace TQDF::IO {

namespace {

constexpr char kMagic[8] = {'T', 'Q', 'D', 'F', 'B', 'I', 'N', '1'};
constexpr std::uint32_t kFormatVersion = 1U;

template <typename T>
void appendPod(std::vector<std::uint8_t>& buf, T value) {
    const auto* bytes = reinterpret_cast<const std::uint8_t*>(&value);
    buf.insert(buf.end(), bytes, bytes + sizeof(T));
}

void appendString(std::vector<std::uint8_t>& buf, std::string_view str) {
    appendPod<std::uint64_t>(buf, static_cast<std::uint64_t>(str.size()));
    const auto* bytes = reinterpret_cast<const std::uint8_t*>(str.data());
    buf.insert(buf.end(), bytes, bytes + str.size());
}

void appendNode(std::vector<std::uint8_t>& buf, const Data::Node* node) {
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
        case Data::ValueKind::String:
            appendString(buf, node->as_string());
            break;
        case Data::ValueKind::List: {
            const auto& items = node->items();
            appendPod<std::uint64_t>(buf, static_cast<std::uint64_t>(items.size()));
            for (const Data::Node* item : items) {
                appendNode(buf, item);
            }
            break;
        }
    }
}

} // namespace

std::vector<std::uint8_t> tqdfToBin(const DocumentMap& sections) {
    std::vector<std::uint8_t> buf;
    buf.reserve(256);

    buf.insert(buf.end(), kMagic, kMagic + sizeof(kMagic));
    appendPod<std::uint32_t>(buf, kFormatVersion);
    appendPod<std::uint64_t>(buf, static_cast<std::uint64_t>(sections.size()));

    for (const auto& [sectionPath, entry] : sections) {
        appendString(buf, sectionPath);
        appendPod<std::uint64_t>(buf, static_cast<std::uint64_t>(entry.fields.size()));

        for (const auto& [key, valPtr] : entry.fields) {
            appendString(buf, key);
            appendNode(buf, static_cast<const Data::Node*>(valPtr));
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