#pragma once

#include "Core.hpp"
#include "Thread.hpp"

namespace Pierre
{
    class ThreadPool
    {
    private:
        std::unique_ptr<Thread[]> threads = nullptr;
        uint numThreads = 0;

    public:
        ThreadPool(uint numThreads = 0);
        ~ThreadPool();

        template<typename T, typename... Args>
        void EnqueueJob(const JobPriority priority, T&& t, Args&&... args)
        {
            PushTask(
                [t = std::forward<T>(t), ... args = std::forward<Args>(args)]() mutable {
                    std::invoke(std::move(t), std::move(args)...);
                },
                priority);
        }

        template<typename T, typename... Args>
        auto SubmitJob(const JobPriority priority, T&& t, Args&&... args)
        {
            using ReturnType = std::invoke_result_t<T, Args...>;

            std::packaged_task<ReturnType()> task(
                [t = std::forward<T>(t), ... args = std::forward<Args>(args)]() mutable {
                    return std::invoke(std::move(t), std::move(args)...);
                });

            std::future<ReturnType> result = task.get_future();
            PushTask([task = std::move(task)]() mutable { task(); }, priority);

            return result;
        }

        void WaitAll();

    private:
        void PushTask(move_only_function<void()> function, const JobPriority priority);
        uint GetBestContenderIndex(const JobPriority priority);
        float GetContenderStandardDev(const JobPriority priority, const float mean);
        static uint GetSystemThreadCount();
        void InitializeThreads(const uint numThreads);
        bool TryStealTask(Job& outJob);

    public:
        ThreadPool(const ThreadPool&) = delete;
        ThreadPool& operator=(const ThreadPool&) = delete;
    };
} // namespace Pierre
