#pragma once

#include "garbage_type.hpp"

namespace TQDF::Guard {

    template <typename T, typename Enable = void>
    struct TracePolicy {
        template <typename Visitor>
        static void trace(const T&, Visitor&&) noexcept {}
    };

    template <typename T>
    void dispatch_trace(const void* obj, void* marker_ctx, MarkFn mark) {
        const auto* typed = static_cast<const T*>(obj);
        TracePolicy<T>::trace(*typed, [marker_ctx, mark](const void* child) {
            if (child != nullptr) {
                mark(marker_ctx, child);
            }
        });
    }

    template <typename T>
    void dispatch_destroy(void* obj) {
        static_cast<T*>(obj)->~T();
    }

} 