#pragma once

#include "garbage_heap.hpp"
#include "garbage_phases.hpp"
#include "garbage_root.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace TQDF::Guard {
    class GarbageCollector {
        public:
            template <typename T, typename... Args>
            [[nodiscard]] T* create(Args&&... args) {
                return heap_.allocate<T>(std::forward<Args>(args)...);
            }

            void pin_root(const void* obj) {
                roots_.pin(obj);
                marker_.on_pin(obj, phase_ == Phase::Mark);
            }

            void unpin_root(const void* obj) noexcept {
                roots_.unpin(obj);
            }

            template <typename OwnerT, typename ChildT>
            void write_barrier(const OwnerT* owner, const ChildT* child) {
                marker_.on_write_barrier(owner, child, phase_ == Phase::Mark);
            }

            void step(std::size_t budget = 64) {
                if (phase_ == Phase::Idle) {
                    if (heap_.bytes_in_use() < threshold_bytes_) {
                        return;
                    }
                    marker_.begin(heap_, roots_);
                    phase_ = Phase::Mark;
                }

                std::size_t remaining = budget;

                if (phase_ == Phase::Mark) {
                    remaining -= std::min(remaining, marker_.step(remaining));
                    if (marker_.is_done()) {
                        sweeper_.begin(heap_.slot_count());
                        phase_ = Phase::Sweep;
                    }
                }

                if (phase_ == Phase::Sweep && remaining > 0) {
                    sweeper_.step(heap_, remaining);
                    if (sweeper_.is_done()) {
                        threshold_bytes_ = std::max<std::size_t>(heap_.bytes_in_use() * 2, 512 * 1024);
                        phase_ = Phase::Idle;
                    }
                }
            }

            void collect_full() {
                if (phase_ == Phase::Idle) {
                    marker_.begin(heap_, roots_);
                    phase_ = Phase::Mark;
                }
                while (phase_ != Phase::Idle) {
                    step(static_cast<std::size_t>(-1));
                }
            }

            void shutdown() noexcept {
                roots_.clear();
                heap_.destroy_all();
                phase_ = Phase::Idle;
            }

            [[nodiscard]] RootSet& roots() noexcept { return roots_; }
            [[nodiscard]] std::size_t bytes_in_use() const noexcept { return heap_.bytes_in_use(); }

        private:
            enum class Phase : uint8_t {
                Idle,
                Mark,
                Sweep
            };

            ObjectHeap heap_;
            RootSet roots_;
            MarkPhase marker_;
            SweepPhase sweeper_;
            Phase phase_ = Phase::Idle;
            std::size_t threshold_bytes_ = 512 * 1024;
    };
}