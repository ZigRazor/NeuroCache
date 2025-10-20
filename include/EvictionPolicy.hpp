#pragma once
#include <memory>
#include <cmath>
#include "CacheEntry.hpp"

namespace NeuroCache
{

    template <typename Key, typename Value>
    class EvictionPolicy
    {
    public:
        virtual ~EvictionPolicy() = default;
        virtual double score(const CacheEntry<Key, Value> &entry) const = 0;
    };

    template <typename Key, typename Value>
    class LRUEviction : public EvictionPolicy<Key, Value>
    {
    public:
        double score(const CacheEntry<Key, Value> &entry) const override
        {
            using clock = std::chrono::steady_clock;
            auto age = std::chrono::duration_cast<std::chrono::seconds>(clock::now() - entry.lastAccess).count();
            return static_cast<double>(age);
        }
    };

    template <typename Key, typename Value>
    class FrequencyEviction : public EvictionPolicy<Key, Value>
    {
    public:
        double score(const CacheEntry<Key, Value> &entry) const override
        {
            return 1.0 / (1.0 + static_cast<double>(entry.accessCount));
        }
    };

} // namespace NeuroCache
