#include "io_bin_to_tqd.hpp"
#include "value_node.hpp"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace TQDF::IO {

namespace {

constexpr char kMagic[8] = {'T', 'Q', 'D', 'F', 'B', 'I', 'N', '1'};
constexpr std::uint32_t kFormatVersion = 2U;

class BinReader {
public:
    BinReader(const std::uint8_t* data, std::size_t size) noexcept
        : data_(data), size_(size), pos_(0) {}

    [[nodiscard]] bool hasBytes(std::size_t count) const noexcept {
        return (data_ != nullptr) && (count <= (size_ - pos_));
    }

    template <typename T>
    bool readPod(T& out, std::string& err) {
        if (!hasBytes(sizeof(T))) {
            err = "Binary veride beklenmeyen son (POD okuma hatasi).";
            return false;
        }
        std::memcpy(&out, data_ + pos_, sizeof(T));
        pos_ += sizeof(T);
        return true;
    }

    bool readRawString(std::string& out, std::string& err) {
        std::uint32_t len = 0;
        if (!readPod<std::uint32_t>(len, err)) {
            return false;
        }
        const auto strLen = static_cast<std::size_t>(len);
        if (!hasBytes(strLen)) {
            err = "Binary veride eksik metin uzunlugu.";
            return false;
        }
        out.assign(reinterpret_cast<const char*>(data_ + pos_), strLen);
        pos_ += strLen;
        return true;
    }

    bool readStringRef(const std::vector<std::string>& stringTable, std::string& out, std::string& err) {
        std::uint32_t id = 0;
        if (!readPod<std::uint32_t>(id, err)) {
            return false;
        }
        if (static_cast<std::size_t>(id) >= stringTable.size()) {
            err = "Binary veride gecersiz string table indeksi.";
            return false;
        }
        out = stringTable[static_cast<std::size_t>(id)];
        return true;
    }

    Data::Node* readNode(
        const std::vector<std::string>& stringTable,
        Guard::GarbageCollector& gc,
        std::string& err
    ) {
        std::uint8_t rawKind = 0;
        if (!readPod<std::uint8_t>(rawKind, err)) {
            return nullptr;
        }

        const auto kind = static_cast<Data::ValueKind>(rawKind);
        switch (kind) {
            case Data::ValueKind::Null:
                return gc.create<Data::Node>(Data::ValueKind::Null);
            case Data::ValueKind::Section:
                return gc.create<Data::Node>(Data::ValueKind::Section);
            case Data::ValueKind::Bool: {
                std::uint8_t rawBool = 0;
                if (!readPod<std::uint8_t>(rawBool, err)) {
                    return nullptr;
                }
                return gc.create<Data::Node>(rawBool != 0U);
            }
            case Data::ValueKind::Int: {
                std::int64_t val = 0;
                if (!readPod<std::int64_t>(val, err)) {
                    return nullptr;
                }
                return gc.create<Data::Node>(val);
            }
            case Data::ValueKind::Float: {
                double val = 0.0;
                if (!readPod<double>(val, err)) {
                    return nullptr;
                }
                return gc.create<Data::Node>(val);
            }
            case Data::ValueKind::String: {
                std::string strVal;
                if (!readStringRef(stringTable, strVal, err)) {
                    return nullptr;
                }
                return gc.create<Data::Node>(std::move(strVal));
            }
            case Data::ValueKind::List: {
                std::uint32_t count = 0;
                if (!readPod<std::uint32_t>(count, err)) {
                    return nullptr;
                }
                Data::Node* listNode = gc.create<Data::Node>(Data::ValueKind::List);
                for (std::uint32_t i = 0; i < count; ++i) {
                    Data::Node* item = readNode(stringTable, gc, err);
                    if (item == nullptr) {
                        return nullptr;
                    }
                    listNode->push_item(gc, item);
                }
                return listNode;
            }
        }

        err = "Gecersiz binary ValueKind degeri.";
        return nullptr;
    }

private:
    const std::uint8_t* data_;
    std::size_t size_;
    std::size_t pos_;
};

} // namespace

BinToTqdfResult binToTqdf(
    const std::uint8_t* data,
    std::size_t size,
    Guard::GarbageCollector& gc
) {
    BinReader reader(data, size);
    std::string err;

    if (!reader.hasBytes(sizeof(kMagic))) {
        return BinToTqdfResult{false, {}, "Binary baslik (magic) okunamadi."};
    }

    char magicBuf[8]{};
    std::memcpy(magicBuf, data, sizeof(kMagic));
    if (std::memcmp(magicBuf, kMagic, sizeof(kMagic)) != 0) {
        return BinToTqdfResult{false, {}, "Gecersiz TQDF binary imzasi."};
    }

    // Magic baytlarini atla
    std::uint8_t ignoredMagic[8]{};
    (void)reader.readPod(ignoredMagic, err);

    std::uint32_t version = 0;
    if (!reader.readPod<std::uint32_t>(version, err)) {
        return BinToTqdfResult{false, {}, err};
    }
    if (version != kFormatVersion) {
        return BinToTqdfResult{false, {}, "Desteklenmeyen binary format surumu."};
    }

    std::uint32_t stringCount = 0;
    if (!reader.readPod<std::uint32_t>(stringCount, err)) {
        return BinToTqdfResult{false, {}, err};
    }

    std::vector<std::string> stringTable;
    stringTable.reserve(static_cast<std::size_t>(stringCount));
    for (std::uint32_t i = 0; i < stringCount; ++i) {
        std::string s;
        if (!reader.readRawString(s, err)) {
            return BinToTqdfResult{false, {}, err};
        }
        stringTable.push_back(std::move(s));
    }

    std::uint32_t sectionCount = 0;
    if (!reader.readPod<std::uint32_t>(sectionCount, err)) {
        return BinToTqdfResult{false, {}, err};
    }

    DocumentMap sections;
    for (std::uint32_t s = 0; s < sectionCount; ++s) {
        std::string sectionPath;
        if (!reader.readStringRef(stringTable, sectionPath, err)) {
            return BinToTqdfResult{false, {}, err};
        }

        std::uint32_t fieldCount = 0;
        if (!reader.readPod<std::uint32_t>(fieldCount, err)) {
            return BinToTqdfResult{false, {}, err};
        }

        auto& entry = sections[sectionPath];
        for (std::uint32_t f = 0; f < fieldCount; ++f) {
            std::string key;
            if (!reader.readStringRef(stringTable, key, err)) {
                return BinToTqdfResult{false, {}, err};
            }
            Data::Node* valNode = reader.readNode(stringTable, gc, err);
            if (valNode == nullptr) {
                return BinToTqdfResult{false, {}, err};
            }
            entry.fields[key] = valNode;
        }
    }

    return BinToTqdfResult{true, std::move(sections), {}};
}

BinToTqdfResult binToTqdf(
    const std::vector<std::uint8_t>& buffer,
    Guard::GarbageCollector& gc
) {
    return binToTqdf(buffer.data(), buffer.size(), gc);
}

BinToTqdfResult readTqdfBinFile(
    std::string_view filePath,
    Guard::GarbageCollector& gc
) {
    const std::string resolved = normalizeTqbPath(filePath);
    std::ifstream ifs{resolved, std::ios::binary | std::ios::ate};
    if (!ifs.is_open()) {
        return BinToTqdfResult{false, {}, "Binary dosya acilamadi: " + resolved};
    }

    const std::streamsize endPos = ifs.tellg();
    if (endPos < 0) {
        return BinToTqdfResult{false, {}, "Binary dosya boyutu alinamadi: " + resolved};
    }

    std::vector<std::uint8_t> buffer(static_cast<std::size_t>(endPos));
    ifs.seekg(0, std::ios::beg);
    if (!buffer.empty()) {
        ifs.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
    }

    if (!ifs.good() && !buffer.empty()) {
        return BinToTqdfResult{false, {}, "Binary dosya okunamadi: " + resolved};
    }

    return binToTqdf(buffer, gc);
}

} // namespace TQDF::IO