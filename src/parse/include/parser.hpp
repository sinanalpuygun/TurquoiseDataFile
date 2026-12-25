#pragma once

#include "garbage_collector.hpp"
#include "garbage_root.hpp"
#include "parse_commend.hpp"
#include "parse_header.hpp"
#include "parse_mdl_error.hpp"
#include "parse_mdl_result.hpp"
#include "parse_mdl_template_field.hpp"
#include "parse_multi_command.hpp"
#include "parse_sub_header.hpp"
#include "type_registry.hpp"
#include "value_node.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace TQDF::Parse {

    class Parser {
        public:
            explicit Parser(Guard::GarbageCollector& gc);
            ~Parser() = default;

            Parser(const Parser&) = delete;
            Parser& operator=(const Parser&) = delete;

            [[nodiscard]] Model::ParseResult parseText(std::string_view source);
            [[nodiscard]] bool parseLine(std::string_view rawLine, std::size_t lineNumber);

            [[nodiscard]] Data::Node* rootSection() const noexcept { return rootSection_; }
            [[nodiscard]] Data::Node* currentSection() const noexcept { return currentSection_; }
            [[nodiscard]] const std::optional<Model::ParseError>& lastError() const noexcept { return lastError_; }
            [[nodiscard]] const std::unordered_map<std::string, std::vector<Model::TemplateFieldSpec>>&
            templateRulesBySection() const noexcept {
                return templateRulesBySection_;
            }

            [[nodiscard]] std::string sectionPathOf(const Data::Node* section) const {
                if (section == nullptr) {
                    return {};
                }
                const auto it = sectionPathsByNode_.find(section);
                return (it != sectionPathsByNode_.end()) ? it->second : std::string{};
            }

            void reset();

        private:
            Data::Node* getOrCreateSectionPath(const std::vector<std::string>& segments);
            bool handleTemplateDirective(std::string_view trimmedLine, std::size_t lineNumber);
            bool handleFieldLine(std::string_view trimmedLine, std::size_t lineNumber);
            void recordTemplateRule(const std::string& sectionPath, const Model::TemplateFieldSpec& spec);
            bool validateTemplates();
            void setError(std::size_t lineNumber, std::string msg);

            Guard::GarbageCollector& gc_;
            Type::TypeRegistry typeRegistry_{};
            ParseMultiComment multiComment_;
            ParseComment singleComment_;
            ParseHeader headerParser_;
            ParseSubHeader subHeaderParser_;

            Data::Node* rootSection_{nullptr};
            Data::Node* currentSection_{nullptr};
            std::optional<Guard::RootRef<Data::Node>> rootPin_{};
            std::unordered_map<std::string, Data::Node*> sectionsByPath_{};
            std::unordered_map<const Data::Node*, std::string> sectionPathsByNode_{};
            std::unordered_map<std::string, std::vector<Model::TemplateFieldSpec>> templateRulesBySection_{};
            std::vector<Data::Node*> sectionStack_{};
            std::optional<Model::ParseError> lastError_{};
    };

} 