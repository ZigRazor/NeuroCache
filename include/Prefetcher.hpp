#pragma once
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <functional>
#include <atomic>

namespace NeuroCache
{

    // Simple background prefetcher that executes fetch callbacks asynchronously.
    class Prefetcher
    {
    public:
        using Task = std::function<void()>;

        Prefetcher() : done_(false)
        {
            worker_ = std::thread([this]()
                                  { run(); });
        }

        ~Prefetcher()
        {
            {
                std::lock_guard<std::mutex> lock(mu_);
                done_ = true;
                cv_.notify_all();
            }
            if (worker_.joinable())
                worker_.join();
        }

        void submit(Task t)
        {
            {
                std::lock_guard<std::mutex> lock(mu_);
                tasks_.push(std::move(t));
            }
            cv_.notify_one();
        }

    private:
        void run()
        {
            while (true)
            {
                Task task;
                {
                    std::unique_lock<std::mutex> lock(mu_);
                    cv_.wait(lock, [this]()
                             { return done_ || !tasks_.empty(); });
                    if (done_ && tasks_.empty())
                        return;
                    task = std::move(tasks_.front());
                    tasks_.pop();
                }
                try
                {
                    task();
                }
                catch (...)
                { /* swallow */
                }
            }
        }

        std::thread worker_;
        std::mutex mu_;
        std::condition_variable cv_;
        std::queue<Task> tasks_;
        bool done_;
    };

} // namespace NeuroCache
