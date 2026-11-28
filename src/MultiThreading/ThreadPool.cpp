#include "ThreadPool.hpp"

namespace Pierre
{
    ThreadPool::ThreadPool(uint numThreads)
    {
        uint systemThreadCount = GetSystemThreadCount();
        std::println("System Thread Count: {}", systemThreadCount);

        if (numThreads > systemThreadCount)
        {
            ThreadPoolError("ThreadPool Num Threads exceeds system capacity!");
        }

        if (numThreads == 0)
        {
            numThreads = systemThreadCount;
        }

        InitializeThreads(numThreads);
    }

    ThreadPool::~ThreadPool()
    {
        for (uint i = 0; i < numThreads; i++)
        {
            threads[i].StopQueue();
        }

        for (uint i = 0; i < numThreads; i++)
        {
            threads[i].Join();
        }
    }

    void ThreadPool::WaitAll()
    {
        for (uint i = 0; i < numThreads; i++)
        {
            threads[i].Wait();
        }
    }

    void ThreadPool::PushTask(move_only_function<void()> task, JobPriority priority)
    {
        uint index = GetBestContenderIndex(priority);
        threads[index].PushJob(Job(std::move(task), priority));
    }

    uint ThreadPool::GetBestContenderIndex(const JobPriority priority)
    {
        float mean = 1.0f - (static_cast<float>(priority) / static_cast<float>(NUM_JOB_PRIORITIES - 1));
        float stdDev = GetContenderStandardDev(priority, mean);

        float lowestScore = FLT_MAX;
        uint lowestIndex = 0;

        for (uint i = 0; i < numThreads; i++)
        {
            float x = static_cast<float>(i) / static_cast<float>(numThreads);
            float expTerm = (x - mean) / stdDev;
            float weight = std::exp((expTerm * expTerm) * 0.5f);

            float currentJobs = static_cast<float>(threads[i].GetJobCount());
            float currentScore = currentJobs * weight;

            if (currentScore < lowestScore)
            {
                lowestScore = currentScore;
                lowestIndex = i;
            }
        }

        return lowestIndex;
    }

    float ThreadPool::GetContenderStandardDev(const JobPriority priority, const float mean)
    {
        float totalClog = 0.0f;
        float totalJobs = 0.0f;
        float k = 1.0f / (1.2f - mean);

        for (uint i = 0; i < numThreads; i++)
        {
            float currentJobs = static_cast<float>(threads[i].GetJobCount());
            totalJobs += currentJobs;

            float x = static_cast<float>(i) / static_cast<float>(numThreads);
            float quadTerm = (x - mean) * k;
            float weight = std::max(0.0f, -(quadTerm * quadTerm) + 1.0f);

            totalClog += currentJobs * weight;
        }

        if (totalJobs == 0.0f)
        {
            return 0.15f;
        }

        totalClog /= totalJobs;
        return std::lerp(0.15f, 2.0f, totalClog);
    }

    uint ThreadPool::GetSystemThreadCount()
    {
        uint threadCount = static_cast<uint>(std::thread::hardware_concurrency());
        return std::max(threadCount, 1u);
    }

    void ThreadPool::InitializeThreads(const uint numThreads)
    {
        this->numThreads = numThreads;
        threads = std::make_unique<Thread[]>(numThreads);

        auto tryStealTask = [this](Job& outJob) -> bool { return TryStealTask(outJob); };

        for (uint i = 0; i < numThreads; i++)
        {
            threads[i].WakeUp(tryStealTask);
        }
    }

    bool ThreadPool::TryStealTask(Job& outJob)
    {
        for (uint i = 0; i < numThreads; i++)
        {
            Thread& currentThread = threads[i];

            if (currentThread.GetJobCount() == 0)
                continue;

            if (currentThread.RobFromQueue(outJob))
                return true;
        }

        return false;
    }
} // namespace Pierre
