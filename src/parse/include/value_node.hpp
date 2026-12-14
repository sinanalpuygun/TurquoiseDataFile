#pragma once

#include "garbage_collector.hpp"
#include "garbage_trace.hpp"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace TQDF::Data {

    enum class ValueKind : uint8_t {
        Null,
        Bool,
        Int,
        Float,
        String,
        List,
        Section
    };
    struct FieldEntry {
        std::string key;
        void* value_node = nullptr;
    };
    class Node {
        public:
            explicit Node(ValueKind kind) noexcept : kind_(kind) {}

            explicit Node(bool v) noexcept : kind_(ValueKind::Bool), bool_val_(v) {}
            explicit Node(std::int64_t v) noexcept : kind_(ValueKind::Int), int_val_(v) {}
            explicit Node(double v) noexcept : kind_(ValueKind::Float), float_val_(v) {}
            explicit Node(std::string v) noexcept : kind_(ValueKind::String), str_val_(std::move(v)) {}

            [[nodiscard]] ValueKind kind() const noexcept { return kind_; }

            [[nodiscard]] bool as_bool() const noexcept { return bool_val_; }
            [[nodiscard]] std::int64_t as_int() const noexcept { return int_val_; }
            [[nodiscard]] double as_float() const noexcept { return float_val_; }
            [[nodiscard]] const std::string& as_string() const noexcept { return str_val_; }

            [[nodiscard]] const std::vector<Node*>& items() const noexcept { return list_items_; }
            [[nodiscard]] const std::vector<FieldEntry>& fields() const noexcept { return fields_; }
            [[nodiscard]] const std::vector<Node*>& children() const noexcept { return child_sections_; }

            void push_item(Guard::GarbageCollector& gc, Node* item) {
                list_items_.push_back(item);
                gc.write_barrier(this, item);
            }

            void set_field(Guard::GarbageCollector& gc, std::string key, Node* val) {
                for (auto& entry : fields_) {
                    if (entry.key == key) {
                        entry.value_node = val;
                        gc.write_barrier(this, val);
                        return;
                    }
                }
                fields_.push_back(FieldEntry{std::move(key), val});
                gc.write_barrier(this, val);
            }

            void add_child_section(Guard::GarbageCollector& gc, Node* child) {
                child_sections_.push_back(child);
                gc.write_barrier(this, child);
            }

        private:
            ValueKind kind_{ValueKind::Null};
            bool bool_val_{false};
            std::int64_t int_val_{0};
            double float_val_{0.0};
            std::string str_val_{};
            std::vector<Node*> list_items_{};
            std::vector<FieldEntry> fields_{};
            std::vector<Node*> child_sections_{};
    };

}
namespace TQDF::Guard {
    template <>
    struct TracePolicy<TQDF::Data::Node> {
        template <typename Visitor>
        static void trace(const TQDF::Data::Node& node, Visitor&& visit) {
            switch (node.kind()) {
                case TQDF::Data::ValueKind::List: {
                    for (const TQDF::Data::Node* item : node.items()) {
                        if (item != nullptr) {
                            visit(item);
                        }
                    }
                    break;
                }
                case TQDF::Data::ValueKind::Section: {
                    for (const auto& field : node.fields()) {
                        if (field.value_node != nullptr) {
                            visit(field.value_node);
                        }
                    }
                    for (const TQDF::Data::Node* child : node.children()) {
                        if (child != nullptr) {
                            visit(child);
                        }
                    }
                    break;
                }
                default:
                    break;
            }
        }
    };
} 