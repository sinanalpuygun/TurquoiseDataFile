#pragma once

#include "garbage_heap.hpp"
#include "garbage_root.hpp"
#include <cstddef>
#include <vector>

namespace TQDF::Guard {

class MarkPhase {
    public:
        void begin(const ObjectHeap& heap, const RootSet& roots) {
            queue_.clear();

            for (std::size_t i = 0; i < heap.slot_count(); ++i) {
                void* obj = heap.object_at(i);
                if (obj != nullptr) {
                    ObjectHeap::header_of(obj).mark_state = MARK_UNMARKED;
                }
            }

            for (void* root : roots.items()) {
                push_if_unmarked(root);
            }

            done_ = false;
        }

        std::size_t step(std::size_t budget) {
            std::size_t processed = 0;

            while (!queue_.empty() && processed < budget) {
                void* current = queue_.back();
                queue_.pop_back();

                Header& hdr = ObjectHeap::header_of(current);
                if (hdr.mark_state == MARK_VISITED) {
                    continue;
                }

                hdr.mark_state = MARK_VISITED;
                ++processed;

                if (hdr.trace != nullptr) {
                    hdr.trace(current, this, &MarkPhase::on_child);
                }
            }

            if (queue_.empty()) {
                done_ = true;
            }
            return processed;
        }

        void on_write_barrier(const void* owner, const void* child, bool active) {
            if (!active || owner == nullptr || child == nullptr) {
                return;
            }
            if (ObjectHeap::header_of(owner).mark_state == MARK_VISITED) {
                push_if_unmarked(const_cast<void*>(child));
            }
        }

        void on_pin(const void* obj, bool active) {
            if (active && obj != nullptr) {
                push_if_unmarked(const_cast<void*>(obj));
            }
        }

        [[nodiscard]] bool is_done() const noexcept { return done_; }

    private:
        static void on_child(void* ctx, const void* child_obj) {
            auto* self = static_cast<MarkPhase*>(ctx);
            self->push_if_unmarked(const_cast<void*>(child_obj));
        }

        void push_if_unmarked(void* obj) {
            if (obj == nullptr) {
                return;
            }
            Header& hdr = ObjectHeap::header_of(obj);
            if (hdr.mark_state == MARK_UNMARKED) {
                hdr.mark_state = MARK_QUEUED;
                queue_.push_back(obj);
            }
        }

        std::vector<void*> queue_;
        bool done_ = true;
    };

    class SweepPhase {
    public:
        void begin(std::size_t slot_count) noexcept {
            index_ = 0;
            done_ = (slot_count == 0);
        }

        std::size_t step(ObjectHeap& heap, std::size_t budget) {
            std::size_t processed = 0;

            while (!done_ && processed < budget) {
                if (index_ >= heap.slot_count()) {
                    heap.compact_nulls();
                    done_ = true;
                    break;
                }

                void* obj = heap.object_at(index_);
                ++processed;

                if (obj != nullptr) {
                    Header& hdr = ObjectHeap::header_of(obj);
                    if (hdr.mark_state == MARK_UNMARKED && hdr.pin_count == 0) {
                        heap.free_at(index_);
                    } else {
                        hdr.mark_state = MARK_UNMARKED;
                    }
                }
                ++index_;
            }

            if (!done_ && index_ >= heap.slot_count()) {
                heap.compact_nulls();
                done_ = true;
            }

            return processed;
        }

        [[nodiscard]] bool is_done() const noexcept { return done_; }

    private:
        std::size_t index_ = 0;
        bool done_ = true;
    };

} 