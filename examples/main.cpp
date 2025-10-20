#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include "AdaptiveCache.hpp"
#include "LearningRate.hpp"
#include "LearnedEvictionPolicy.hpp"
#include "RLModels.hpp"

int main()
{
    using namespace NeuroCache;

    auto qModel = std::make_unique<QLearningTable>(1000, 1000, 1000, 0.1, 0.9);
    auto learnedPolicy = std::make_unique<LearnedEviction<std::string, std::string>>(std::move(qModel));

    AdaptiveCache<std::string, std::string> cache(
        60,
        std::move(learnedPolicy),
        std::make_unique<InverseTimeDecay>(1.0, 0.1),
        16 // allocator preallocates 16 entries
    );

    // Install a simple origin loader used by prefetch (simulated I/O)
    // auto originLoader = [](const std::string &k) -> std::optional<std::string>
    // {
    //     // Simulate I/O delay
    //     std::this_thread::sleep_for(std::chrono::milliseconds(50));
    //     return std::optional<std::string>(std::string("loaded_") + k);
    // };

    cache.put("a", "alpha", 40);
    cache.put("b", "beta", 40);
    cache.put("c", "gamma", 40);

    std::cout << "Cache initialized with Q-learning eviction.\n";
    std::cout << "Cache size: " << cache.size() << ", used: " << cache.usedBytes() << " bytes\n";

    auto va = cache.get("a");
    auto vb = cache.get("b");
    auto vc = cache.get("c");

    if (va)
        std::cout << "Retrieved a: " << *va << "\n";

    for (int i = 0; i < 10; ++i)
    {
        auto v = cache.get("a");
    }
    // schedule a prefetch for "x"
    // cache.prefetch("x", originLoader);

    cache.put("d", "delta", 40);
    auto vd = cache.get("d");
    std::cout << "Cache size after inserting d: " << cache.size() << ", used: " << cache.usedBytes() << " bytes\n";

    // allow prefetch to complete
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    std::cout << "Telemetry: hits=" << cache.telemetry().hits.load() << " misses=" << cache.telemetry().misses.load()
              << " evictions=" << cache.telemetry().evictions.load() << /* " prefetches=" << cache.telemetry().prefetches.load() <<*/ "\n";

    return 0;
}
