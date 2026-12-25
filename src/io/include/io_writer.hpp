#pragma once

#include "parse_mdl_template_field.hpp"
#include "value_node.hpp"

#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace TQDF::IO {

    using FieldMap = std::map<std::string, const Data::Node*>;

    struct SectionEntry {
        FieldMap fields{};
        std::vector<Parse::Model::TemplateFieldSpec> templates{};
    };

    // "meta" -> { ... }, "meta.physics" -> { ... }
    using DocumentMap = std::map<std::string, SectionEntry>;

    // Plain key-value map: 'meta.title' -> '"TQDF Demo"' or raw text
    using FlatStringMap = std::map<std::string, std::string>;

    enum class ExportFormat {
        Tqd,
        Json
    };

    [[nodiscard]] std::string normalizeTqdfPath(std::string_view filePath);

    // DocumentMap -> Plain key-value map (e.g. 'meta.physics.gravity' -> '9.81')
    [[nodiscard]] FlatStringMap toMap(const DocumentMap& sections, bool includeTypeTag = false);

    // DocumentMap -> JSON text
    [[nodiscard]] std::string toJson(const DocumentMap& sections, int indentStep = 2);

    // Generates a standard include line/block for the included .tqdf files
    [[nodiscard]] std::string formatInclude(std::string_view includedPath, bool useAtDirective = true);

    // DocumentMap -> text in TQDF format
    [[nodiscard]] std::string serializeTqdf(const DocumentMap& sections, bool writeExplicitTypes = false);

    // Writes to the {filename}.tqdf file
    [[nodiscard]] bool writeTqdfFile(
        std::string_view filePath,
        const DocumentMap& sections,
        std::string* outError = nullptr,
        bool writeExplicitTypes = false
    );

    // Exports to a file as TQDF or JSON
    [[nodiscard]] bool exportDocument(
        std::string_view filePath,
        const DocumentMap& sections,
        ExportFormat format,
        std::string* outError = nullptr
    );

} 