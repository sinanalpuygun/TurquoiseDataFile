#pragma once

#include "value_node.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace TQDF::Query {

    class ValueRef {
        public:
            explicit ValueRef(const Data::Node* node) noexcept;

            [[nodiscard]] bool exists() const noexcept;
            [[nodiscard]] const Data::Node* node() const noexcept;
            [[nodiscard]] Data::ValueKind kind() const noexcept;

            [[nodiscard]] std::optional<bool> asBool() const noexcept;
            [[nodiscard]] std::optional<std::int64_t> asInt() const noexcept;
            [[nodiscard]] std::optional<double> asFloat() const noexcept;
            [[nodiscard]] std::optional<std::string_view> asString() const noexcept;
            [[nodiscard]] std::vector<ValueRef> items() const;
            [[nodiscard]] ValueRef item(std::size_t index) const;

        private:
            const Data::Node* node_{nullptr};
    };

} 