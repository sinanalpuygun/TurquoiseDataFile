#pragma once

#include "garbage_collector.hpp"
#include "io_writer.hpp"
#include "parser.hpp"
#include "value_node.hpp"

#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace TQDF::IO {

struct SectionTreeNode {
    FieldMap fields{};
    std::map<std::string, SectionTreeNode> subHeaders{};
};

using SectionTreeMap = std::map<std::string, SectionTreeNode>;

struct ReadTqdfResult {
    bool ok{false};
    std::string resolvedPath{};
    DocumentMap sections{};
    SectionTreeMap headerTree{};
    std::optional<Parse::Model::ParseError> error{};
};

[[nodiscard]] ReadTqdfResult readTqdfFile(
    std::string_view filePath,
    Guard::GarbageCollector& gc,
    Parse::Parser& parser
);

[[nodiscard]] SectionTreeMap buildHeaderTree(const DocumentMap& flatSections);

} // namespace TQDF::IO