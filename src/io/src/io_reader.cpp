#include "io_reader.hpp"
#include "value_node.hpp"
#include <cstddef>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace TQDF::IO {
    namespace {

        std::vector<std::string> splitHeaderPath(std::string_view path) {
            std::vector<std::string> segments;
            std::size_t start = 0;

            while (start <= path.size()) {
                const std::size_t dotPos = path.find('.', start);
                if (dotPos == std::string_view::npos) {
                    segments.emplace_back(path.substr(start));
                    break;
                }
                segments.emplace_back(path.substr(start, dotPos - start));
                start = dotPos + 1;
            }

            return segments;
        }

        void collectFlatSections(
            const Data::Node* node,
            const std::string& currentPath,
            const Parse::Parser& parser,
            DocumentMap& outSections
        ) {
            if (node == nullptr) {
                return;
            }

           if (!currentPath.empty()) {
                auto& entry = outSections[currentPath];
                for (const auto& [key, valPtr] : node->fields()) {
                    entry.fields[key] = static_cast<const Data::Node*>(valPtr);
                }

                const auto& tplMap = parser.templateRulesBySection();
                if (const auto tplIt = tplMap.find(currentPath); tplIt != tplMap.end()) {
                    entry.templates = tplIt->second;
                }
            }

            for (const Data::Node* childSec : node->children()) {
                if (childSec == nullptr) {
                    continue;
                }

                std::string nextPath = parser.sectionPathOf(childSec);
                if (nextPath.empty()) {
                    nextPath = currentPath;
                }

                collectFlatSections(childSec, nextPath, parser, outSections);
            }
        }

    } 

    SectionTreeMap buildHeaderTree(const DocumentMap& flatSections) {
        SectionTreeMap rootHeaders;

        for (const auto& [sectionPath, entry] : flatSections) {
            const auto parts = splitHeaderPath(sectionPath);
            if (parts.empty() || parts.front().empty()) {
                continue;
            }

            SectionTreeNode& topHeader = rootHeaders[parts.front()];
            if (parts.size() == 1) {
                for (const auto& [key, valNode] : entry.fields) {
                    topHeader.fields[key] = valNode;
                }
                continue;
            }

            SectionTreeNode* cursor = &topHeader;
            for (std::size_t i = 1; i < parts.size(); ++i) {
                if (!parts[i].empty()) {
                    cursor = &cursor->subHeaders[parts[i]];
                }
            }

            for (const auto& [key, valNode] : entry.fields) {
                cursor->fields[key] = valNode;
            }
        }

        return rootHeaders;
    }

    ReadTqdfResult readTqdfFile(
        std::string_view filePath,
        Guard::GarbageCollector& gc,
        Parse::Parser& parser
    ) {
        (void)gc;

        const std::string resolvedPath = normalizeTqdfPath(filePath);
        std::ifstream ifs{resolvedPath};
        if (!ifs.is_open()) {
            return ReadTqdfResult{
                false,
                resolvedPath,
                {},
                {},
                Parse::Model::ParseError{0, "TQDF dosyasi acilamadi: " + resolvedPath}
            };
        }

        std::ostringstream buffer;
        buffer << ifs.rdbuf();

        const auto parseRes = parser.parseText(buffer.str());
        if (!parseRes.ok) {
            return ReadTqdfResult{false, resolvedPath, {}, {}, parseRes.error};
        }

        DocumentMap flatSections;
        collectFlatSections(parseRes.rootSection, "", parser, flatSections);

        SectionTreeMap tree = buildHeaderTree(flatSections);

        return ReadTqdfResult{
            true,
            resolvedPath,
            std::move(flatSections),
            std::move(tree),
            std::nullopt
        };
    }

}