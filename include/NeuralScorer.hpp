#pragma once
#include <vector>
#include <memory>
#include <cmath>
#include "CacheEntry.hpp"

namespace NeuroCache
{

    // Abstract learned model interface
    class LearnedModel
    {
    public:
        virtual ~LearnedModel() = default;
        // returns a single score for the given features
        virtual double predict(const std::vector<double> &features) const = 0;
    };

    // Small linear model implementation (works out-of-the-box)
    class LinearModel : public LearnedModel
    {
    public:
        LinearModel(std::vector<double> weights, double bias = 0.0)
            : weights_(std::move(weights)), bias_(bias) {}
        double predict(const std::vector<double> &features) const override
        {
            double s = bias_;
            size_t n = std::min(weights_.size(), features.size());
            for (size_t i = 0; i < n; ++i)
                s += weights_[i] * features[i];
            return s;
        }

    private:
        std::vector<double> weights_;
        double bias_;
    };

#ifdef ONNXRUNTIME_AVAILABLE
// ONNX Runtime based wrapper (only compiled when ONNX Runtime is available)
#include <onnxruntime_cxx_api.h>
    class ONNXModel : public LearnedModel
    {
    public:
        explicit ONNXModel(const std::string &modelPath)
            : env_(ORT_LOGGING_LEVEL_WARNING, "NeuroCache"), session_(nullptr)
        {
            Ort::SessionOptions opts;
            opts.SetIntraOpNumThreads(1);
            session_ = Ort::Session(env_, modelPath.c_str(), opts);
        }
        double predict(const std::vector<double> &features) const override
        {
            // Minimal inference: one float input of shape [1, N]
            Ort::AllocatorWithDefaultOptions alloc;
            std::vector<int64_t> input_shape = {1, static_cast<int64_t>(features.size())};
            size_t input_tensor_size = features.size();
            std::vector<float> input_tensor(input_tensor_size);
            for (size_t i = 0; i < input_tensor_size; ++i)
                input_tensor[i] = static_cast<float>(features[i]);

            auto memory_info = Ort::MemoryInfo::CreateCpu(OrtDeviceAllocator, OrtMemTypeCPU);
            Ort::Value input = Ort::Value::CreateTensor<float>(memory_info, input_tensor.data(), input_tensor_size, input_shape.data(), input_shape.size());

            const char *input_names[] = {session_.GetInputNameAllocated(0, alloc).get()};
            const char *output_names[] = {session_.GetOutputNameAllocated(0, alloc).get()};

            auto output_tensors = session_.Run(Ort::RunOptions{nullptr}, input_names, &input, 1, output_names, 1);
            float *out = output_tensors.front().GetTensorMutableData<float>();
            return static_cast<double>(out[0]);
        }

    private:
        Ort::Env env_;
        Ort::Session session_;
    };
#endif

}