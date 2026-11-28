#pragma once

#include "Core.hpp"
#include "Job.hpp"
#include "Counter.hpp"

namespace Pierre
{
    class alignas(64) Thread
    {
    private:
        mutex queueMutex;
        condition_variable conditionVar;
        bool stopQueue = false;
        priority_queue<Job> jobQueue;
        Counter pendingJobs{};
        thread threadHandle;

    public:
        Thread();
        ~Thread();

        void PushJob(Job job);
        void StopQueue();
        void Join();
        uint GetJobCount() const;
        void Wait();

    private:
        void Worker();

    public:
        Thread(const Thread&) = delete;
        Thread& operator=(const Thread&) = delete;
    };
} // namespace Pierre
