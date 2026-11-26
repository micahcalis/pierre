#pragma once

#include <thread>
#include <memory>
#include <vector>
#include <cstdint>
#include <print>
#include <stdexcept>
#include <mutex>
#include <functional>
#include <condition_variable>
#include <queue>
#include <future>
#include <algorithm>
#include "Job.hpp"

namespace Beer
{
    using std::unique_ptr;
    using std::vector;
    using std::mutex;
    using std::thread;
    using std::condition_variable;
    using std::function;
    using std::priority_queue;
    typedef std::uint32_t uint;

    class ThreadPool
    {
    private:
        vector<thread> threads;
        mutex queueMutex;
        condition_variable conditionVar;
        bool stopQueue = false;
        priority_queue<Job> jobQueue;

    public:
        ThreadPool(uint numThreads = 0);
        ~ThreadPool();
        void Worker();

        template<typename T, typename... Args>
        auto EnqueueJob(T&& t, Args&&... args, JobPriority priority)
        {
            using ReturnType = std::invoke_result_t<T, Args...>;

            std::packaged_task<ReturnType()> task(
                [t = std::forward<T>(t), ... args = std::forward<Args>(args)]() mutable {
                    return std::invoke(std::move(t), std::move(args)...);
                });

            std::future<ReturnType> result = task.get_future();

            {
                std::unique_lock<mutex> lock(queueMutex);
                jobQueue.push(Job{[task = std::move(task)]() mutable { task(); }, priority});
            }

            conditionVar.notify_one();
            return result;
        }

    private:
        static uint GetSystemThreadCount();
        void InitializeThreads(const uint numThreads);
    };
} // namespace Beer
