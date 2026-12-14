#pragma once

#include "value_node.hpp"

#include <map>
#include <string>
#include <string_view>

namespace TQDF::IO {

using FieldMap = std::map<std::string, const Data::Node*>;

struct SectionEntry {
    FieldMap fields{};
};

// "meta" -> { ... }, "meta.physics" -> { ... }
using DocumentMap = std::map<std::string, SectionEntry>;

// Düz anahtar haritası: "meta.title" -> "\"TQDF Demo\"" veya ham metin
using FlatStringMap = std::map<std::string, std::string>;

enum class ExportFormat {
    Tqdf,
    Json
};

[[nodiscard]] std::string normalizeTqdfPath(std::string_view filePath);

// DocumentMap -> Düz anahtar-değer haritası (ör: "meta.physics.gravity" -> "9.81")
[[nodiscard]] FlatStringMap toMap(const DocumentMap& sections, bool includeTypeTag = false);

// DocumentMap -> JSON metni
[[nodiscard]] std::string toJson(const DocumentMap& sections, int indentStep = 2);

// Dahil edilen .tqdf dosyaları için standart include satırı/bloğu üretir
[[nodiscard]] std::string formatInclude(std::string_view includedPath, bool useAtDirective = true);

// DocumentMap -> TQDF formatlı metin
[[nodiscard]] std::string serializeTqdf(const DocumentMap& sections, bool writeExplicitTypes = false);

// {filename}.tqdf dosyasına yazar
[[nodiscard]] bool writeTqdfFile(
    std::string_view filePath,
    const DocumentMap& sections,
    std::string* outError = nullptr,
    bool writeExplicitTypes = false
);

// TQDF veya JSON olarak dosyaya dışa aktarır
[[nodiscard]] bool exportDocument(
    std::string_view filePath,
    const DocumentMap& sections,
    ExportFormat format,
    std::string* outError = nullptr
);

} 