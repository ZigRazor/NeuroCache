#include <gtest/gtest.h>
#include "AdaptiveCache.hpp"
#include "EvictionPolicy.hpp"
#include "LearningRate.hpp"

using namespace NeuroCache;

TEST(AdaptiveCacheTest, BasicPutGet)
{
    AdaptiveCache<int, int> cache(
        100,
        std::make_unique<FrequencyEviction<int, int>>(),
        std::make_unique<InverseTimeDecay>(1.0, 0.05),
        8);

    cache.put(1, 10, 30);
    cache.put(2, 20, 30);
    cache.put(3, 30, 30);
    EXPECT_EQ(cache.size(), 3);

    auto v = cache.get(1);
    ASSERT_TRUE(v.has_value());
    EXPECT_EQ(*v, 10);
}

TEST(AdaptiveCacheTest, EvictionRespectsBudget)
{
    AdaptiveCache<int, int> cache(
        100,
        std::make_unique<FrequencyEviction<int, int>>(),
        std::make_unique<InverseTimeDecay>(1.0, 0.05),
        8);

    cache.put(1, 10, 40);
    cache.put(2, 20, 40);
    cache.put(3, 30, 40);
    EXPECT_LE(cache.usedBytes(), 100);
}

TEST(AdaptiveCacheTest, TelemetryCounts)
{
    AdaptiveCache<std::string, std::string> cache(
        128,
        std::make_unique<FrequencyEviction<std::string, std::string>>(),
        std::make_unique<InverseTimeDecay>(1.0, 0.1),
        8);

    cache.put("a", "alpha", 40);
    cache.put("b", "beta", 40);

    auto v = cache.get("a");
    auto miss = cache.get("c");

    EXPECT_EQ(cache.telemetry().hits.load(), 1);
    EXPECT_EQ(cache.telemetry().misses.load(), 1);
}