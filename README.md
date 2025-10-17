# NeuroCache

NeuroCache is a compact C++ template library that implements an adaptive, memory-aware cache for edge devices. This project provides:

- Template `NeuroCache<Key, Value>` with memory budget accounting.
- Pluggable eviction policies (LRU, frequency-based) implemented as policy objects.
- Simple learning-rate component to simulate adaptive behavior (Inverse Time Decay provided).
- CMake build system, a demo, and a unit test.

## Build

```bash
mkdir build && cd build
cmake ..
cmake --build .
ctest -V
./neurocache_demo
```

## Notes & Next steps

- Current implementation keeps everything simple and header-friendly for easy cross-compilation to edge targets.
- You can add more sophisticated policies (neural-scored eviction, hybrid scoring), instrumentation, metrics, async prefetch, or persistence.
- For a production edge-targeted build, replace `std::chrono::steady_clock` with a platform-specific clock if necessary and avoid dynamic memory by using pools.
