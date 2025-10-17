#pragma once
#include <memory>
#include <cmath>

namespace NeuroCache
{

    // Abstract eviction policy which assigns a score to an entry (lower = better candidate to evict)
    template <typename Key, typename Value>
    class EvictionPolicy
    {
    public:
        virtual ~EvictionPolicy() = default;
        virtual double score(const CacheEntry<Key, Value> &entry) const = 0;
    };

    // LRU policy: older lastAccess -> lower score (more likely to evict)
    template <typename Key, typename Value>
    class LRUEviction : public EvictionPolicy<Key, Value>
    {
    public:
        double score(const CacheEntry<Key, Value> &entry) const override
        {
            // use time since last access in seconds
            using clock = std::chrono::steady_clock;
            auto age = std::chrono::duration_cast<std::chrono::seconds>(clock::now() - entry.lastAccess).count();
            return static_cast<double>(age);
        }
    };

    // LFU-style policy using access count
    template <typename Key, typename Value>
    class FrequencyEviction : public EvictionPolicy<Key, Value>
    {
    public:
        double score(const CacheEntry<Key, Value> &entry) const override
        {
            // lower accessCount -> higher eviction priority; invert count
            return 1.0 / (1.0 + static_cast<double>(entry.accessCount));
        }
    };

} // namespace NeuroCache
