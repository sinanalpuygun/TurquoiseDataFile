#pragma once

#include "garbage_heap.hpp"
#include <algorithm>
#include <vector>

namespace TQDF::Guard {
    class RootSet {
        public:
            void pin(const void* obj) {
                if (obj == nullptr) {
                    return;
                }
                Header& hdr = ObjectHeap::header_of(obj);
                ++hdr.pin_count;

                void* mutable_obj = const_cast<void*>(obj);
                if (std::find(roots_.begin(), roots_.end(), mutable_obj) == roots_.end()) {
                    roots_.push_back(mutable_obj);
                }
            }

            void unpin(const void* obj) noexcept {
                if (obj == nullptr) {
                    return;
                }
                Header& hdr = ObjectHeap::header_of(obj);
                if (hdr.pin_count > 0) {
                    --hdr.pin_count;
                }
                if (hdr.pin_count == 0) {
                    void* mutable_obj = const_cast<void*>(obj);
                    auto it = std::find(roots_.begin(), roots_.end(), mutable_obj);
                    if (it != roots_.end()) {
                        roots_.erase(it);
                    }
                }
            }

            void clear() noexcept {
                for (void* obj : roots_) {
                    if (obj != nullptr) {
                        ObjectHeap::header_of(obj).pin_count = 0;
                    }
                }
                roots_.clear();
            }

            [[nodiscard]] const std::vector<void*>& items() const noexcept { return roots_; }

        private:
            std::vector<void*> roots_;
        };

        template <typename T>
        class RootRef {
        public:
            RootRef(RootSet& roots, T* ptr)
                : roots_(&roots), ptr_(ptr) {
                if (ptr_ != nullptr) {
                    roots_->pin(ptr_);
                }
            }

            ~RootRef() {
                if (ptr_ != nullptr && roots_ != nullptr) {
                    roots_->unpin(ptr_);
                }
            }

            RootRef(const RootRef& other)
                : roots_(other.roots_), ptr_(other.ptr_) {
                if (ptr_ != nullptr && roots_ != nullptr) {
                    roots_->pin(ptr_);
                }
            }

            RootRef& operator=(const RootRef& other) {
                if (this != &other) {
                    if (ptr_ != nullptr && roots_ != nullptr) {
                        roots_->unpin(ptr_);
                    }
                    roots_ = other.roots_;
                    ptr_ = other.ptr_;
                    if (ptr_ != nullptr && roots_ != nullptr) {
                        roots_->pin(ptr_);
                    }
                }
                return *this;
            }

            RootRef(RootRef&& other) noexcept
                : roots_(other.roots_), ptr_(other.ptr_) {
                other.ptr_ = nullptr;
            }

            RootRef& operator=(RootRef&& other) noexcept {
                if (this != &other) {
                    if (ptr_ != nullptr && roots_ != nullptr) {
                        roots_->unpin(ptr_);
                    }
                    roots_ = other.roots_;
                    ptr_ = other.ptr_;
                    other.ptr_ = nullptr;
                }
                return *this;
            }

            [[nodiscard]] T* get() const noexcept { return ptr_; }
            T* operator->() const noexcept { return ptr_; }
            T& operator*() const noexcept { return *ptr_; }

        private:
            RootSet* roots_ = nullptr;
            T* ptr_ = nullptr;
    };

} 