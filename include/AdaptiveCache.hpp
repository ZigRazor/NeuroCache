#pragma once
#include <unordered_map>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include "CacheEntry.hpp"
#include "EvictionEngine.hpp"
#include "EvictionPolicy.hpp"
#include "LearningRate.hpp"

namespace NeuroCache
{

    template <typename Key, typename Value>
    class AdaptiveCache
    {
    public:
        using Entry = CacheEntry<Key, Value>;
        using EntryPtr = std::shared_ptr<Entry>;

        AdaptiveCache(size_t memoryBudgetBytes,
                      std::unique_ptr<EvictionPolicy<Key, Value>> policy,
                      std::unique_ptr<LearningRate> lr)
            : budget_(memoryBudgetBytes), policy_(std::move(policy)), lr_(std::move(lr)), used_(0) {}

        std::optional<Value> get(const Key &key)
        {
            std::lock_guard<std::mutex> lock(mu_);
            auto it = map_.find(key);
            if (it == map_.end())
                return std::nullopt;
            it->second->touch();
            lr_->update();
            return it->second->value;
        }

        void put(const Key &key, const Value &value, size_t sizeBytes)
        {
            std::lock_guard<std::mutex> lock(mu_);
            auto it = map_.find(key);
            if (it != map_.end())
            {
                used_ -= it->second->sizeBytes;
                it->second->value = value;
                it->second->sizeBytes = sizeBytes;
                it->second->touch();
                used_ += sizeBytes;
                ensureBudget();
                return;
            }
            EntryPtr e = std::make_shared<Entry>(key, value, sizeBytes);
            map_.emplace(key, e);
            used_ += sizeBytes;
            ensureBudget();
        }

        size_t size() const
        {
            std::lock_guard<std::mutex> lock(mu_);
            return map_.size();
        }
        size_t usedBytes() const
        {
            std::lock_guard<std::mutex> lock(mu_);
            return used_;
        }

    private:
        void ensureBudget()
        {
            while (used_ > budget_)
            {
                EvictionEngine<Key, Value> engine;
                auto victim = engine.chooseVictim(map_, *policy_);
                if (!victim)
                    break;
                auto it = map_.find(*victim);
                if (it == map_.end())
                    break;
                used_ -= it->second->sizeBytes;
                map_.erase(it);
                lr_->update();
            }
        }

        mutable std::mutex mu_;
        std::unordered_map<Key, EntryPtr> map_;
        size_t budget_;
        std::unique_ptr<EvictionPolicy<Key, Value>> policy_;
        std::unique_ptr<LearningRate> lr_;
        size_t used_;
    };

} // namespace NeuroCache
