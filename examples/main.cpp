#include <iostream>
#include <string>
#include "AdaptiveCache.hpp"
#include "EvictionPolicy.hpp"
#include "LearningRate.hpp"

int main()
{
    using namespace NeuroCache;

    AdaptiveCache<std::string, std::string> cache(
        128,
        std::make_unique<LRUEviction<std::string, std::string>>(),
        std::make_unique<InverseTimeDecay>(1.0, 0.1));

    cache.put("a", "alpha", 40);
    cache.put("b", "beta", 40);
    cache.put("c", "gamma", 40);

    std::cout << "Cache size after inserts: " << cache.size() << " usedBytes=" << cache.usedBytes() << "\n";
    auto v = cache.get("a");
    if (v)
        std::cout << "got a=" << *v << "\n";
    cache.put("d", "delta", 40);
    std::cout << "Cache size after inserting d: " << cache.size() << " usedBytes=" << cache.usedBytes() << "\n";

    return 0;
}