#pragma once
#include <cstddef>
#include <vector>
#include <mutex>
#include <stdexcept>

namespace NeuroCache
{

    // Simple fixed-size object pool allocator for CacheEntry objects.
    // This avoids dynamic allocation at runtime (after initialization).
    template <typename T>
    class FixedAllocator
    {
    public:
        explicit FixedAllocator(size_t capacity) : capacity_(capacity), pool_(capacity), freeList_(capacity)
        {
            for (size_t i = 0; i < capacity_; ++i)
                freeList_[i] = static_cast<int>(i);
            freeTop_ = static_cast<int>(capacity_ - 1);
            // placement-new will be performed by construct
        }

        // allocate returns index in pool
        int allocate()
        {
            std::lock_guard<std::mutex> lock(mu_);
            if (freeTop_ < 0)
                throw std::runtime_error("FixedAllocator: out of memory");
            int idx = freeList_[freeTop_--];
            return idx;
        }

        void deallocate(int idx)
        {
            std::lock_guard<std::mutex> lock(mu_);
            if (idx < 0 || static_cast<size_t>(idx) >= capacity_)
                return;
            freeList_[++freeTop_] = idx;
        }

        template <typename... Args>
        T *construct(int idx, Args &&...args)
        {
            if (idx < 0 || static_cast<size_t>(idx) >= capacity_)
                return nullptr;
            T *ptr = &pool_[idx];
            new (ptr) T(std::forward<Args>(args)...);
            return ptr;
        }

        void destroy(int idx)
        {
            if (idx < 0 || static_cast<size_t>(idx) >= capacity_)
                return;
            T *ptr = &pool_[idx];
            ptr->~T();
        }

        size_t capacity() const { return capacity_; }

    private:
        size_t capacity_;
        std::vector<T> pool_;       // storage
        std::vector<int> freeList_; // stack of free indices
        int freeTop_;
        mutable std::mutex mu_;
    };

} // namespace NeuroCache