#pragma once

#include "garbage_collector.hpp"
#include "parser.hpp"
#include "io_writer.hpp"
#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace TQDF::IO {

    struct SectionTreeNode {
        FieldMap fields{};
        std::map<std::string, SectionTreeNode> subHeaders{};
    };

    // Main heading -> SectionTreeNode (subheadings organised hierarchically within subHeaders)
    using SectionTreeMap = std::map<std::string, SectionTreeNode>;

    struct ReadTqdfResult {
        bool ok{false};
        std::string resolvedPath{};
       // Flat / dotted roadmap: ‘meta’, ‘meta.physics’
        DocumentMap sections{};   
        // Hierarchical heading and subheading map   
        SectionTreeMap headerTree{};  
        std::optional<Parse::Model::ParseError> error{};
    };

    [[nodiscard]] ReadTqdfResult readTqdfFile(
        std::string_view filePath,
        Guard::GarbageCollector& gc,
        Parse::Parser& parser
    );

    // Generates header and sub-header maps directly from the parsed root node
    [[nodiscard]] SectionTreeMap buildHeaderTree(const DocumentMap& flatSections);

} 