#pragma once

#include "garbage_trace.hpp"
#include "garbage_type.hpp"

#include <algorithm>
#include <new>
#include <type_traits>
#include <utility>
#include <vector>

namespace TQDF::Guard {

    class ObjectHeap {
        public:
            ObjectHeap() = default;
            ~ObjectHeap() { destroy_all(); }

            ObjectHeap(const ObjectHeap&) = delete;
            ObjectHeap& operator=(const ObjectHeap&) = delete;

            template <typename T, typename... Args>
            [[nodiscard]] T* allocate(Args&&... args) {
                static_assert(!std::is_reference_v<T>, "Managed type cannot be a reference");
                static_assert(std::is_destructible_v<T>, "Managed type must be destructible");

                const std::size_t align = std::max<std::size_t>(alignof(Header), alignof(T));
                const std::size_t header_end = ((sizeof(Header) + alignof(T) - 1) / alignof(T)) * alignof(T);
                const std::size_t total_size = header_end + sizeof(T);

                auto* raw = static_cast<std::byte*>(::operator new(total_size, std::align_val_t{align}));
                auto* obj_ptr = raw + header_end;

                auto* hdr = new (raw) Header{};
                hdr->raw_block = raw;
                hdr->obj_addr = obj_ptr;
                hdr->alloc_size = total_size;
                hdr->alloc_align = align;
                hdr->mark_state = MARK_UNMARKED;
                hdr->destroy = &dispatch_destroy<T>;
                hdr->trace = &dispatch_trace<T>;

                T* instance = new (obj_ptr) T(std::forward<Args>(args)...);
                live_objects_.push_back(instance);
                bytes_in_use_ += total_size;
                return instance;
            }

            static Header& header_of(const void* obj) noexcept {
                const auto* bytes = static_cast<const std::byte*>(obj);
                const std::size_t max_pad = ((sizeof(Header) + alignof(std::max_align_t) - 1) / alignof(std::max_align_t)) * alignof(std::max_align_t);
                (void)max_pad;
                for (std::size_t pad = 0; pad <= 256; pad += alignof(Header)) {
                    const auto* candidate_bytes = bytes - sizeof(Header) - pad;
                    const auto* candidate = reinterpret_cast<const Header*>(candidate_bytes);
                    if (candidate->obj_addr == obj) {
                        return *const_cast<Header*>(candidate);
                    }
                }
                return *const_cast<Header*>(reinterpret_cast<const Header*>(bytes - sizeof(Header)));
            }

            void free_at(std::size_t index) noexcept {
                void* obj = live_objects_[index];
                if (obj == nullptr) {
                    return;
                }

                Header& hdr = header_of(obj);
                const std::size_t size = hdr.alloc_size;
                const std::size_t align = hdr.alloc_align;
                std::byte* raw = hdr.raw_block;
                DestroyFn dtor = hdr.destroy;

                if (dtor != nullptr) {
                    dtor(obj);
                }

                bytes_in_use_ -= size;
                ::operator delete(raw, std::align_val_t{align});
                live_objects_[index] = nullptr;
            }

            void compact_nulls() {
                live_objects_.erase(
                    std::remove(live_objects_.begin(), live_objects_.end(), nullptr),
                    live_objects_.end()
                );
            }

            void destroy_all() noexcept {
                for (std::size_t i = 0; i < live_objects_.size(); ++i) {
                    free_at(i);
                }
                live_objects_.clear();
                bytes_in_use_ = 0;
            }

            [[nodiscard]] std::size_t slot_count() const noexcept { return live_objects_.size(); }
            [[nodiscard]] void* object_at(std::size_t index) const noexcept { return live_objects_[index]; }
            [[nodiscard]] std::size_t bytes_in_use() const noexcept { return bytes_in_use_; }

        private:
            std::vector<void*> live_objects_;
            std::size_t bytes_in_use_ = 0;
    };

}