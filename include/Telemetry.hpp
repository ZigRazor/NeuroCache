#pragma once
#include <atomic>
#include <cstdint>

namespace NeuroCache
{

    struct Telemetry
    {
        std::atomic<uint64_t> hits{0};
        std::atomic<uint64_t> misses{0};
        std::atomic<uint64_t> evictions{0};
        std::atomic<uint64_t> prefetches{0};

        void recordHit() { hits.fetch_add(1, std::memory_order_relaxed); }
        void recordMiss() { misses.fetch_add(1, std::memory_order_relaxed); }
        void recordEviction() { evictions.fetch_add(1, std::memory_order_relaxed); }
        void recordPrefetch() { prefetches.fetch_add(1, std::memory_order_relaxed); }
    };

} // namespace NeuroCache