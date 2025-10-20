#pragma once
#include <atomic>
#include <cstddef>

namespace NeuroCache
{

    class LearningRate
    {
    public:
        explicit LearningRate(double rate = 1.0) : rate_(rate) {}
        virtual ~LearningRate() = default;
        virtual double get() const { return rate_.load(); }
        virtual void update() = 0;

    protected:
        std::atomic<double> rate_;
    };

    class InverseTimeDecay : public LearningRate
    {
    public:
        InverseTimeDecay(double initial, double decay)
            : LearningRate(initial), initial_(initial), decay_(decay), step_(0) {}
        void update() override
        {
            ++step_;
            double v = initial_ / (1.0 + decay_ * static_cast<double>(step_));
            rate_.store(v);
        }

    private:
        double initial_;
        double decay_;
        size_t step_;
    };

} // namespace NeuroCache
