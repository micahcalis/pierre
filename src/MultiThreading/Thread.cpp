#include "Thread.hpp"

namespace Pierre
{
    Thread::Thread() = default;

    Thread::~Thread()
    {
        StopQueue();
        Join();
    }

    void Thread::WakeUp(function<bool(Job&)> tryStealTask)
    {
        this->tryStealTask = std::move(tryStealTask);
        stopQueue = false;
        threadHandle = thread([this] { Worker(); });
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

    bool Thread::RobFromQueue(Job& outJob)
    {
        std::unique_lock<mutex> lock(queueMutex, std::try_to_lock);

        if (!lock.owns_lock() || jobQueue.empty())
            return false;

        outJob = std::move(const_cast<Job&>(jobQueue.top()));
        jobQueue.pop();
        pendingJobs.SubAtomic(1);

        return true;
    }

    void Thread::Worker()
    {
        try
        {
            while (true)
            {
                move_only_function<void()> currentTask;
                DoQueue(currentTask);
                DoSteal(currentTask);

                if (currentTask)
                {
                    currentTask();
                    pendingJobs.SubAtomic(1);
                    continue;
                }

                if (!WaitIdle())
                    break;
            }
        } catch (const std::exception& e)
        {
            std::cerr << "Worker exception: " << e.what() << "\n";
            std::abort();
        }
    }

    void Thread::DoQueue(std::move_only_function<void()>& outCurrentTask)
    {
        std::unique_lock<mutex> lock(queueMutex);
        if (!jobQueue.empty())
        {
            outCurrentTask = std::move(const_cast<Job&>(jobQueue.top()).Func);
            jobQueue.pop();
        }
    }

    void Thread::DoSteal(std::move_only_function<void()>& outCurrentTask)
    {
        if (!outCurrentTask && tryStealTask)
        {
            pendingJobs.AddAtomic(1);
            Job outJob = Job(nullptr, JobPriority::Top);

            if (tryStealTask(outJob))
            {
                outCurrentTask = std::move(outJob.Func);
            } else
            {
                pendingJobs.SubAtomic(1);
            }
        }
    }

    bool Thread::WaitIdle()
    {
        std::unique_lock<mutex> lock(queueMutex);
        conditionVar.wait(lock,
            [this]() { return stopQueue || !jobQueue.empty(); });

        if (stopQueue && jobQueue.empty())
            return false;

        return true;
    }
} // namespace Pierre
