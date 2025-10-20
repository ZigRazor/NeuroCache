#pragma once
#include <vector>
#include <cmath>
#include <mutex>

namespace NeuroCache
{

    class LearnedModel
    {
    public:
        virtual ~LearnedModel() = default;
        // Return score for features
        virtual double predict(const std::vector<double> &features) const = 0;
        // Online update: state (features), reward, nextState
        virtual void update(const std::vector<double> &state, double reward, const std::vector<double> &nextState) = 0;
    };

    // Simple linear policy trained by gradient-descent-like update
    class GradientDescentPolicy : public LearnedModel
    {
    public:
        GradientDescentPolicy(size_t dim, double lr = 0.01)
            : weights_(dim, 0.0), bias_(0.0), lr_(lr) {}

        double predict(const std::vector<double> &features) const override
        {
            double s = bias_;
            for (size_t i = 0; i < features.size() && i < weights_.size(); ++i)
                s += weights_[i] * features[i];
            return s;
        }

        void update(const std::vector<double> &state, double reward, const std::vector<double> &nextState) override
        {
            // TD-style target: here we use reward as target (could use reward + gamma * nextPred)
            double pred = predict(state);
            double error = reward - pred;
            std::lock_guard<std::mutex> lock(mu_);
            for (size_t i = 0; i < state.size() && i < weights_.size(); ++i)
            {
                weights_[i] += lr_ * error * state[i];
            }
            bias_ += lr_ * error;
        }

        const std::vector<double> &weights() const { return weights_; }
        double bias() const { return bias_; }

    private:
        std::vector<double> weights_;
        double bias_;
        double lr_;
        mutable std::mutex mu_;
    };

    // Tiny discrete Q-table (illustrative — discretizes states coarsely)
    class QLearningTable : public LearnedModel
    {
    public:
        QLearningTable(size_t ageBins = 4, size_t accessBins = 4, size_t sizeBins = 4, double alpha = 0.1, double gamma = 0.9)
            : ageBins_(ageBins), accessBins_(accessBins), sizeBins_(sizeBins), alpha_(alpha), gamma_(gamma)
        {
            table_.assign(ageBins_ * accessBins_ * sizeBins_, 0.0);
        }

        double predict(const std::vector<double> &features) const override
        {
            size_t idx = idxFromFeatures(features);
            return table_.at(idx);
        }

        void update(const std::vector<double> &state, double reward, const std::vector<double> &nextState) override
        {
            size_t sIdx = idxFromFeatures(state);
            size_t nIdx = idxFromFeatures(nextState);
            double q = table_[sIdx];
            double qNext = table_[nIdx];
            table_[sIdx] = q + alpha_ * (reward + gamma_ * qNext - q);
        }

    private:
        size_t idxFromFeatures(const std::vector<double> &f) const
        {
            // expect features: [age_minutes, access_count, size_kb]
            auto clamp = [](double x, double lo, double hi)
            { return std::min(hi, std::max(lo, x)); };
            double age = clamp(f.size() > 0 ? f[0] : 0.0, 0.0, 10.0);
            double access = clamp(f.size() > 1 ? f[1] : 0.0, 0.0, 100.0);
            double size = clamp(f.size() > 2 ? f[2] : 0.0, 0.0, 1024.0);
            size_t a = static_cast<size_t>((age / 10.0) * (ageBins_ - 1) + 0.5);
            size_t ac = static_cast<size_t>((access / 100.0) * (accessBins_ - 1) + 0.5);
            size_t sz = static_cast<size_t>((size / 1024.0) * (sizeBins_ - 1) + 0.5);
            return (a * accessBins_ + ac) * sizeBins_ + sz;
        }

        size_t ageBins_, accessBins_, sizeBins_;
        double alpha_, gamma_;
        std::vector<double> table_;
    };

} // namespace NeuroCache