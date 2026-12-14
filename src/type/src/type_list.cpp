#include "type_list.hpp"
#include "type_registry.hpp"
#include "value_node.hpp"

#include <cctype>
#include <cstddef>
#include <string>
#include <vector>

namespace TQDF::Type {

    namespace {

        std::string_view trimView(std::string_view sv) noexcept {
            std::size_t start = 0;
            while (start < sv.size() && std::isspace(static_cast<unsigned char>(sv[start])) != 0) {
                ++start;
            }

            std::size_t end = sv.size();
            while (end > start && std::isspace(static_cast<unsigned char>(sv[end - 1])) != 0) {
                --end;
            }

            return sv.substr(start, end - start);
        }

        bool splitTopLevelListElements(
            std::string_view inner,
            std::vector<std::string_view>& outItems,
            std::string& outError
        ) {
            outItems.clear();
            int bracketDepth = 0;
            bool inSingleQuote = false;
            bool inDoubleQuote = false;
            std::size_t elemStart = 0;

            for (std::size_t i = 0; i < inner.size(); ++i) {
                const char ch = inner[i];

                if (ch == '\'' && !inDoubleQuote) {
                    if (i == 0 || inner[i - 1] != '\\') {
                        inSingleQuote = !inSingleQuote;
                    }
                    continue;
                }

                if (ch == '"' && !inSingleQuote) {
                    if (i == 0 || inner[i - 1] != '\\') {
                        inDoubleQuote = !inDoubleQuote;
                    }
                    continue;
                }

                if (!inSingleQuote && !inDoubleQuote) {
                    if (ch == '[') {
                        ++bracketDepth;
                    } else if (ch == ']') {
                        --bracketDepth;
                        if (bracketDepth < 0) {
                            outError = "Liste icinde beklenmeyen ']' karakteri.";
                            return false;
                        }
                    } else if (ch == ',' && bracketDepth == 0) {
                        outItems.push_back(trimView(inner.substr(elemStart, i - elemStart)));
                        elemStart = i + 1;
                    }
                }
            }

            if (inSingleQuote || inDoubleQuote) {
                outError = "Liste elemaninda kapatilmamis tirnak isareti var.";
                return false;
            }

            if (bracketDepth != 0) {
                outError = "Liste icinde eslesmeyen '[' veya ']' parantez var.";
                return false;
            }

            if (elemStart < inner.size()) {
                outItems.push_back(trimView(inner.substr(elemStart)));
            }
            return true;
        }
    } 

    Parse::Model::TypeParseOutput TypeList::parse(
        std::string_view rawValue,
        Guard::GarbageCollector& gc
    ) const {
        const std::string_view trimmed = trimView(rawValue);
        if (trimmed.size() < 2 || trimmed.front() != '[' || trimmed.back() != ']') {
            return {false, nullptr, "Liste degeri '[' ile baslayip ']' ile bitmelidir."};
        }

        const std::string_view inner = trimView(trimmed.substr(1, trimmed.size() - 2));
        auto* listNode = gc.create<Data::Node>(Data::ValueKind::List);

        if (inner.empty()) {
            return {true, listNode, {}};
        }

        std::vector<std::string_view> rawElements;
        std::string splitError;
        if (!splitTopLevelListElements(inner, rawElements, splitError)) {
            return {false, nullptr, std::move(splitError)};
        }

        for (std::string_view elem : rawElements) {
            if (elem.empty()) {
                return {false, nullptr, "Liste icinde bos eleman tespit edildi."};
            }

            // Liste diğer tiplerin adını bilmez; tüm eleman çözümlemesini TypeRegistry'ye devreder
            const auto parsedElem = registry_.parseElement(elem, gc);
            if (!parsedElem.ok || parsedElem.node == nullptr) {
                return {
                    false,
                    nullptr,
                    parsedElem.error.empty() ? "Liste elemani ayristirilamadi." : parsedElem.error
                };
            }

            listNode->push_item(gc, parsedElem.node);
        }

        return {true, listNode, {}};
    }
} 