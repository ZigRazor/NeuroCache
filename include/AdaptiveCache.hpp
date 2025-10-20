#pragma once
#include <unordered_map>
#include <list>
#include <memory>
#include <chrono>
#include <optional>
#include <atomic>
#include <mutex>
#include "CacheEntry.hpp"
#include "EvictionPolicy.hpp"
#include "LearnedEvictionPolicy.hpp"
#include "LearningRate.hpp"

namespace NeuroCache
{

    // Telemetry information for cache usage statistics
    struct CacheTelemetry
    {
        std::atomic<size_t> hits{0};
        std::atomic<size_t> misses{0};
        std::atomic<size_t> evictions{0};
        std::atomic<size_t> insertions{0};

        void recordHit() { ++hits; }
        void recordMiss() { ++misses; }
        void recordEviction() { ++evictions; }
        void recordInsertion() { ++insertions; }
    };

    template <typename Key, typename Value>
    class AdaptiveCache
    {
    public:
        AdaptiveCache(size_t capacityBytes,
                      std::unique_ptr<EvictionPolicy<Key, Value>> policy,
                      std::unique_ptr<LearningRate> lrSchedule = nullptr,
                      size_t concurrency = 1)
            : capacityBytes_(capacityBytes),
              policy_(std::move(policy)),
              lrSchedule_(std::move(lrSchedule)),
              concurrency_(concurrency),
              usedBytes_(0) {}

        std::optional<Value> get(const Key &key)
        {
            std::lock_guard<std::mutex> lock(mu_);
            auto it = entries_.find(key);
            if (it == entries_.end())
            {
                telemetry_.recordMiss();
                return std::nullopt;
            }
            auto entry = it->second.get();
            entry->touch();
            telemetry_.recordHit();

            // reward positive for cache hit
            if (auto le = dynamic_cast<LearnedEviction<Key, Value> *>(policy_.get()))
            {
                std::vector<double> state = featuresFromEntry(*entry);
                le->model()->update(state, +1.0, state);
            }
            return entry->value;
        }

        void put(const Key &key, const Value &value, size_t sizeBytes)
        {
            std::lock_guard<std::mutex> lock(mu_);

            if (sizeBytes > capacityBytes_)
            {
                // Item too large, ignore
                return;
            }

            auto it = entries_.find(key);
            if (it != entries_.end())
            {
                usedBytes_ -= it->second->sizeBytes;
                it->second->value = value;
                it->second->sizeBytes = sizeBytes;
                it->second->touch();
            }
            else
            {
                auto entry = std::make_unique<CacheEntry<Key, Value>>(key, value, sizeBytes);
                usedBytes_ += sizeBytes;
                telemetry_.recordInsertion();
                entries_[key] = std::move(entry);
            }

            evictIfNeeded();
        }

        void clear()
        {
            std::lock_guard<std::mutex> lock(mu_);
            entries_.clear();
            usedBytes_ = 0;
        }

        size_t size() const
        {
            std::lock_guard<std::mutex> lock(mu_);
            return entries_.size();
        }

        size_t usedBytes() const
        {
            return usedBytes_.load();
        }

        const CacheTelemetry &telemetry() const { return telemetry_; }

    private:
        std::vector<double> featuresFromEntry(const CacheEntry<Key, Value> &e) const
        {
            using clock = std::chrono::steady_clock;
            double age = std::chrono::duration_cast<std::chrono::seconds>(clock::now() - e.lastAccess).count();
            double access = static_cast<double>(e.accessCount);
            double size = static_cast<double>(e.sizeBytes);
            return {age / 60.0, access, size / 1024.0};
        }

        void evictIfNeeded()
        {
            while (usedBytes_ > capacityBytes_ && !entries_.empty())
            {
                Key evictKey;
                double worstScore = -1e9;
                bool found = false;

                for (auto &[key, entryPtr] : entries_)
                {
                    double s = policy_->score(*entryPtr);
                    if (!found || s < worstScore)
                    {
                        worstScore = s;
                        evictKey = key;
                        found = true;
                    }
                }

                if (found)
                {
                    auto it = entries_.find(evictKey);
                    if (it != entries_.end())
                    {
                        usedBytes_ -= it->second->sizeBytes;

                        // reward negative for eviction (bad outcome)
                        if (auto le = dynamic_cast<LearnedEviction<Key, Value> *>(policy_.get()))
                        {
                            std::vector<double> state = featuresFromEntry(*it->second);
                            le->model()->update(state, -1.0, std::vector<double>{0.0, 0.0, 0.0});
                        }

                        telemetry_.recordEviction();
                        entries_.erase(it);
                    }
                }
                else
                {
                    break;
                }
            }
        }

    private:
        size_t capacityBytes_;
        std::unique_ptr<EvictionPolicy<Key, Value>> policy_;
        std::unique_ptr<LearningRate> lrSchedule_;
        size_t concurrency_;
        std::unordered_map<Key, std::unique_ptr<CacheEntry<Key, Value>>> entries_;
        mutable std::mutex mu_;
        std::atomic<size_t> usedBytes_;
        CacheTelemetry telemetry_;
    };

} // namespace NeuroCache