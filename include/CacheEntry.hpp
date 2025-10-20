#pragma once
#include <chrono>
#include <cstddef>

namespace NeuroCache
{

    template <typename Key, typename Value>
    struct CacheEntry
    {
        Key key;
        Value value;
        size_t sizeBytes;
        std::chrono::steady_clock::time_point lastAccess;
        size_t accessCount;

        CacheEntry() : sizeBytes(0), lastAccess(std::chrono::steady_clock::now()), accessCount(0) {}
        CacheEntry(const Key &k, const Value &v, size_t s)
            : key(k), value(v), sizeBytes(s), lastAccess(std::chrono::steady_clock::now()), accessCount(1) {}

        void touch()
        {
            lastAccess = std::chrono::steady_clock::now();
            ++accessCount;
        }
    };

} // namespace NeuroCache