#pragma once
#include <unordered_map>
#include <memory>
#include <optional>
#include "EvictionPolicy.hpp"
#include "CacheEntry.hpp"

namespace NeuroCache
{

    template <typename Key, typename Value>
    class EvictionEngine
    {
    public:
        using Entry = CacheEntry<Key, Value>;
        EvictionEngine() = default;

        // Choose the key to evict from the map, using the supplied policy
        std::optional<Key> chooseVictim(const std::unordered_map<Key, std::shared_ptr<Entry>> &map,
                                        const EvictionPolicy<Key, Value> &policy) const
        {
            if (map.empty())
                return std::nullopt;
            double bestScore = std::numeric_limits<double>::infinity();
            const Key *bestKey = nullptr;
            for (const auto &p : map)
            {
                double s = policy.score(*p.second);
                if (s < bestScore)
                {
                    bestScore = s;
                    bestKey = &p.first;
                }
            }
            if (!bestKey)
                return std::nullopt;
            return *bestKey;
        }
    };

} // namespace NeuroCache
