#pragma once
#include "EvictionPolicy.hpp"
#include "RLModels.hpp"
#include <memory>
#include <vector>

namespace NeuroCache
{

    template <typename Key, typename Value>
    class LearnedEviction : public EvictionPolicy<Key, Value>
    {
    public:
        explicit LearnedEviction(std::unique_ptr<LearnedModel> model)
            : model_(std::move(model)) {}

        double score(const CacheEntry<Key, Value> &entry) const override
        {
            using clock = std::chrono::steady_clock;
            double age = std::chrono::duration_cast<std::chrono::seconds>(clock::now() - entry.lastAccess).count();
            double access = static_cast<double>(entry.accessCount);
            double size = static_cast<double>(entry.sizeBytes);
            std::vector<double> features = {age / 60.0, access, size / 1024.0};
            return model_->predict(features);
        }

        LearnedModel *model() const { return model_.get(); }

    private:
        std::unique_ptr<LearnedModel> model_;
    };

} // namespace NeuroCache
