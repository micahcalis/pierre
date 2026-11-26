#include "ThreadPool.hpp"

namespace Beer
{
    static const uint THREAD_POOL_QUEUE_SIZE = 2048;

    ThreadPool::ThreadPool(uint numThreads)
    {
        uint systemThreadCount = GetSystemThreadCount();
        std::println("System Thread Count: {}", systemThreadCount);

        if (numThreads > systemThreadCount)
        {
            throw std::runtime_error("ThreadPool Num Threads exceeds system capacity");
        }

        if (numThreads == 0)
        {
            numThreads = GetSystemThreadCount();
        }

        InitializeThreads(numThreads);
    }

    ThreadPool::~ThreadPool()
    {
        {
            std::unique_lock<mutex> lock(queueMutex);
            stopQueue = true;
        }

        conditionVar.notify_all();

        for (auto& thread : threads)
        {
            thread.join();
        }
    }

    void ThreadPool::Worker()
    {
        while (true)
        {
            move_only_function<void()> currentTask;
            {
                std::unique_lock<mutex> lock(queueMutex);
                conditionVar.wait(lock,
                    [this]() { return stopQueue || !jobQueue.empty(); });

                if (stopQueue && jobQueue.empty())
                    break;

                if (jobQueue.empty())
                    continue;

                currentTask = std::move(jobQueue.top().Func);
                jobQueue.pop();
            }

            currentTask();
        }
    }

    uint ThreadPool::GetSystemThreadCount()
    {
        uint threadCount = static_cast<uint>(std::thread::hardware_concurrency());
        return std::max(threadCount, 1u);
    }

    void ThreadPool::InitializeThreads(const uint numThreads)
    {
        threads.reserve(numThreads);

        for (uint i = 0; i < numThreads; i++)
        {
            threads.emplace_back([this] { Worker(); });
        }
    }
} // namespace Beer
