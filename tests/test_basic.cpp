#include <cassert>
#include "AdaptiveCache.hpp"
#include "EvictionPolicy.hpp"
#include "LearningRate.hpp"

int main()
{
    using namespace NeuroCache;

    AdaptiveCache<int, int> cache(
        100,
        std::make_unique<FrequencyEviction<int, int>>(),
        std::make_unique<InverseTimeDecay>(1.0, 0.05));

    cache.put(1, 10, 30);
    cache.put(2, 20, 30);
    cache.put(3, 30, 30);
    assert(cache.size() == 3);

    auto v = cache.get(1);
    assert(v && *v == 10);
    cache.put(4, 40, 30);
    assert(cache.usedBytes() <= 100);

    return 0;
}