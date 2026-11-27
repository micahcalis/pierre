#pragma once

#include "Core.hpp"
#include "Job.hpp"
#include "Counter.hpp"

namespace Pierre
{
    class ThreadPool
    {
    private:
        vector<thread> threads;
        mutex queueMutex;
        condition_variable conditionVar;
        bool stopQueue = false;
        priority_queue<Job> jobQueue;
        Counter pendingJobs{};

    public:
        ThreadPool(uint numThreads = 0);
        ~ThreadPool();

        template<typename T, typename... Args>
        void EnqueueJob(JobPriority priority, T&& t, Args&&... args)
        {
            PushTask(
                [t = std::forward<T>(t), ... args = std::forward<Args>(args)]() mutable {
                    std::invoke(std::move(t), std::move(args)...);
                },
                priority);
        }

        template<typename T, typename... Args>
        auto SubmitJob(JobPriority priority, T&& t, Args&&... args)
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
        void Worker();
        void PushTask(move_only_function<void()> function, JobPriority priority);
        static uint GetSystemThreadCount();
        void InitializeThreads(const uint numThreads);

    public:
        ThreadPool(const ThreadPool&) = delete;
        ThreadPool& operator=(const ThreadPool&) = delete;
    };
} // namespace Pierre
