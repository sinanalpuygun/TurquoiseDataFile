#pragma once

#include <cstddef>
#include <cstdint>

namespace TQDF::Guard {
    constexpr int8_t MARK_UNMARKED = -1;
    constexpr int8_t MARK_QUEUED   =  0;
    constexpr int8_t MARK_VISITED  =  1;

    using MarkFn = void (*)(void* marker_ctx, const void* child_obj);
    using DestroyFn = void (*)(void* obj);
    using TraceFn = void (*)(const void* obj, void* marker_ctx, MarkFn mark);

    struct Header {
        std::byte* raw_block = nullptr;
        void* obj_addr = nullptr;
        std::size_t alloc_size = 0;
        std::size_t alloc_align = alignof(std::max_align_t);
        uint32_t pin_count = 0;
        int8_t mark_state = MARK_UNMARKED;
        DestroyFn destroy = nullptr;
        TraceFn trace = nullptr;
    };
}