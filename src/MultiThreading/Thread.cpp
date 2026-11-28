#include "Thread.hpp"

namespace Pierre
{
    Thread::Thread()
        : threadHandle([this] { Worker(); })
    {
    }

    Thread::~Thread()
    {
        StopQueue();
        Join();
    }

    void Thread::PushJob(Job job)
    {
        {
            std::lock_guard<mutex> lock(queueMutex);
            pendingJobs.AddAtomic(1);
            jobQueue.push(std::move(job));
        }

        conditionVar.notify_one();
    }

    void Thread::StopQueue()
    {
        {
            std::unique_lock<mutex> lock(queueMutex);
            stopQueue = true;
        }

        conditionVar.notify_one();
    }

    void Thread::Join()
    {
        if (threadHandle.joinable())
        {
            threadHandle.join();
        }
    }

    uint Thread::GetJobCount() const
    {
        return pendingJobs.ReadAtomic();
    }

    void Thread::Wait()
    {
        pendingJobs.Wait();
    }

    void Thread::Worker()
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
            pendingJobs.SubAtomic(1);
        }
    }
} // namespace Pierre
