#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <memory>
#include <cstddef>
#include <cstdlib>
#include <new>
#include <type_traits>
#include <vector>

namespace sixm {

// -----------------------------------------------------------------------------
// Custom Allocators (Game Engine Style)
// -----------------------------------------------------------------------------

// Linear Allocator (Frame/Scoped allocations)
class SIXM_SHARED_API LinearAllocator {
    uint8* buffer_;
    size_t capacity_;
    size_t offset_;
    size_t alignment_;

public:
    explicit LinearAllocator(size_t capacity, size_t alignment = 16) noexcept
        : buffer_(static_cast<uint8*>(std::aligned_alloc(alignment, capacity))), capacity_(capacity), offset_(0), alignment_(alignment) {}

    ~LinearAllocator() { std::free(buffer_); }

    LinearAllocator(const LinearAllocator&) = delete;
    LinearAllocator& operator=(const LinearAllocator&) = delete;
    LinearAllocator(LinearAllocator&& other) noexcept = default;
    LinearAllocator& operator=(LinearAllocator&& other) noexcept = default;

    [[nodiscard]] void* Allocate(size_t size, size_t align = 16) noexcept {
        size_t aligned_offset = (offset_ + align - 1) & ~(align - 1);
        if (aligned_offset + size > capacity_) return nullptr;
        void* ptr = buffer_ + aligned_offset;
        offset_ = aligned_offset + size;
        return ptr;
    }

    template<typename T, typename... Args>
    [[nodiscard]] T* New(Args&&... args) noexcept {
        void* ptr = Allocate(sizeof(T), alignof(T));
        if (!ptr) return nullptr;
        return new (ptr) T(std::forward<Args>(args)...);
    }

    void Reset() noexcept { offset_ = 0; }
    [[nodiscard]] size_t Used() const noexcept { return offset_; }
    [[nodiscard]] size_t Remaining() const noexcept { return capacity_ - offset_; }
    [[nodiscard]] size_t Capacity() const noexcept { return capacity_; }
};

// Pool Allocator (Fixed-size objects)
template<size_t BlockSize, size_t BlockCount>
class SIXM_SHARED_API PoolAllocator {
    alignas(64) uint8 blocks_[BlockSize * BlockCount];
    std::array<void*, BlockCount> free_list_;
    size_t free_count_;

public:
    PoolAllocator() noexcept {
        for (size_t i = 0; i < BlockCount; ++i) {
            free_list_[i] = blocks_ + i * BlockSize;
        }
        free_count_ = BlockCount;
    }

    [[nodiscard]] void* Allocate() noexcept {
        if (free_count_ == 0) return nullptr;
        return free_list_[--free_count_];
    }

    void Deallocate(void* ptr) noexcept {
        if (free_count_ < BlockCount) {
            free_list_[free_count_++] = ptr;
        }
    }

    template<typename T, typename... Args>
    [[nodiscard]] T* New(Args&&... args) noexcept {
        static_assert(sizeof(T) <= BlockSize, "Type too large for pool");
        void* ptr = Allocate();
        if (!ptr) return nullptr;
        return new (ptr) T(std::forward<Args>(args)...);
    }

    template<typename T>
    void Delete(T* ptr) noexcept {
        if (ptr) {
            ptr->~T();
            Deallocate(ptr);
        }
    }

    [[nodiscard]] size_t FreeCount() const noexcept { return free_count_; }
    [[nodiscard]] size_t UsedCount() const noexcept { return BlockCount - free_count_; }
};

// -----------------------------------------------------------------------------
// Smart Pointers (Game Engine Style)
// -----------------------------------------------------------------------------

// RefCounted Base (Intrusive Ref Counting)
class SIXM_SHARED_API RefCounted {
    mutable std::atomic<int> ref_count_{0};

public:
    RefCounted() = default;
    virtual ~RefCounted() = default;

    void AddRef() const noexcept { ref_count_.fetch_add(1, std::memory_order_relaxed); }
    void Release() const noexcept {
        if (ref_count_.fetch_sub(1, std::memory_order_acq_rel) == 1) {
            delete this;
        }
    }

    [[nodiscard]] int RefCount() const noexcept { return ref_count_.load(std::memory_order_relaxed); }
};

template<typename T>
class SIXM_SHARED_API RefPtr {
    T* ptr_;

    void AddRef(T* p) const noexcept { if (p) p->AddRef(); }
    void Release(T* p) const noexcept { if (p) p->Release(); }

public:
    constexpr RefPtr() noexcept : ptr_(nullptr) {}
    constexpr RefPtr(std::nullptr_t) noexcept : ptr_(nullptr) {}
    explicit RefPtr(T* p) noexcept : ptr_(p) { AddRef(p); }
    RefPtr(const RefPtr& other) noexcept : ptr_(other.ptr_) { AddRef(ptr_); }
    RefPtr(RefPtr&& other) noexcept : ptr_(other.ptr_) { other.ptr_ = nullptr; }

    template<typename U>
    RefPtr(const RefPtr<U>& other) noexcept : ptr_(other.ptr_) { AddRef(ptr_); }

    ~RefPtr() { Release(ptr_); }

    RefPtr& operator=(const RefPtr& other) noexcept {
        if (this != &other) {
            Release(ptr_);
            ptr_ = other.ptr_;
            AddRef(ptr_);
        }
        return *this;
    }

    RefPtr& operator=(RefPtr&& other) noexcept {
        if (this != &other) {
            Release(ptr_);
            ptr_ = other.ptr_;
            other.ptr_ = nullptr;
        }
        return *this;
    }

    RefPtr& operator=(T* p) noexcept {
        if (ptr_ != p) {
            Release(ptr_);
            ptr_ = p;
            AddRef(p);
        }
        return *this;
    }

    [[nodiscard]] T* Get() const noexcept { return ptr_; }
    [[nodiscard]] T& operator*() const noexcept { return *ptr_; }
    [[nodiscard]] T* operator->() const noexcept { return ptr_; }
    [[nodiscard]] explicit operator bool() const noexcept { return ptr_ != nullptr; }

    template<typename U>
    [[nodiscard]] RefPtr<U> Cast() const noexcept {
        return RefPtr<U>(static_cast<U*>(ptr_));
    }

    template<typename U>
    [[nodiscard]] RefPtr<U> DynamicCast() const noexcept {
        return RefPtr<U>(dynamic_cast<U*>(ptr_));
    }
};

// UniquePtr with Custom Deleter
template<typename T, typename Deleter = std::default_delete<T>>
using UniquePtr = std::unique_ptr<T, Deleter>;

template<typename T, typename... Args>
[[nodiscard]] UniquePtr<T> MakeUnique(Args&&... args) {
    return UniquePtr<T>(new T(std::forward<Args>(args)...));
}

template<typename T, typename... Args>
[[nodiscard]] RefPtr<T> MakeRef(Args&&... args) {
    return RefPtr<T>(new T(std::forward<Args>(args)...));
}

// -----------------------------------------------------------------------------
// Memory Utilities
// -----------------------------------------------------------------------------
namespace mem {

[[nodiscard]] SIXM_SHARED_API void* AlignedAlloc(size_t size, size_t alignment) noexcept;
[[nodiscard]] SIXM_SHARED_API void* AlignedRealloc(void* ptr, size_t size, size_t alignment) noexcept;
void AlignedFree(void* ptr) noexcept;

[[nodiscard]] SIXM_FORCE_INLINE bool IsAligned(const void* ptr, size_t alignment) noexcept {
    return (reinterpret_cast<uintptr_t>(ptr) & (alignment - 1)) == 0;
}

void ZeroMemory(void* ptr, size_t size) noexcept;
void CopyMemory(void* dst, const void* src, size_t size) noexcept;
void MoveMemory(void* dst, const void* src, size_t size) noexcept;
int CompareMemory(const void* a, const void* b, size_t size) noexcept;

// Pattern scanning (for game memory)
[[nodiscard]] SIXM_SHARED_API void* FindPattern(const uint8* data, size_t size, std::string_view pattern, std::string_view mask = "") noexcept;
[[nodiscard]] SIXM_SHARED_API std::vector<void*> FindAllPatterns(const uint8* data, size_t size, std::string_view pattern, std::string_view mask = "") noexcept;

} // namespace mem

} // namespace sixm