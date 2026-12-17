#include "value_ref.hpp"

namespace TQDF::Query {

    ValueRef::ValueRef(const Data::Node* node) noexcept : node_(node) {}

    bool ValueRef::exists() const noexcept {
        return node_ != nullptr && node_->kind() != Data::ValueKind::Null;
    }

    const Data::Node* ValueRef::node() const noexcept {
        return node_;
    }

    Data::ValueKind ValueRef::kind() const noexcept {
        if (node_ == nullptr) {
            return Data::ValueKind::Null;
        }
        return node_->kind();
    }

    std::optional<bool> ValueRef::asBool() const noexcept {
        if (node_ == nullptr || node_->kind() != Data::ValueKind::Bool) {
            return std::nullopt;
        }
        return node_->as_bool();
    }

    std::optional<std::int64_t> ValueRef::asInt() const noexcept {
        if (node_ == nullptr || node_->kind() != Data::ValueKind::Int) {
            return std::nullopt;
        }
        return node_->as_int();
    }

    std::optional<double> ValueRef::asFloat() const noexcept {
        if (node_ == nullptr || node_->kind() != Data::ValueKind::Float) {
            return std::nullopt;
        }
        return node_->as_float();
    }

    std::optional<std::string_view> ValueRef::asString() const noexcept {
        if (node_ == nullptr || node_->kind() != Data::ValueKind::String) {
            return std::nullopt;
        }
        return std::string_view{node_->as_string()};
    }

    std::vector<ValueRef> ValueRef::items() const {
        std::vector<ValueRef> out;
        if (node_ == nullptr || node_->kind() != Data::ValueKind::List) {
            return out;
        }
        const auto& rawItems = node_->items();
        out.reserve(rawItems.size());
        for (const Data::Node* itemNode : rawItems) {
            out.emplace_back(itemNode);
        }
        return out;
    }

    ValueRef ValueRef::item(std::size_t index) const {
        if (node_ == nullptr || node_->kind() != Data::ValueKind::List) {
            return ValueRef{nullptr};
        }
        const auto& rawItems = node_->items();
        if (index >= rawItems.size()) {
            return ValueRef{nullptr};
        }
        return ValueRef{rawItems[index]};
    }

} 