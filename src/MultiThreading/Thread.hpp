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
        bool stopQueue = true;
        priority_queue<Job> jobQueue;
        Counter pendingJobs{};
        jthread threadHandle;
        function<bool(Job&)> tryStealTask = nullptr;

    public:
        Thread();
        ~Thread();

        void Start(function<bool(Job&)> tryStealTask);
        void PushJob(Job job);
        void StopQueue();
        void Join();
        uint GetJobCount() const;
        void Wait();
        bool RobFromQueue(Job& outJob);

    private:
        void Worker();
        void DoQueue(std::move_only_function<void()>& outCurrentTask);
        void DoSteal(std::move_only_function<void()>& outCurrentTask);
        bool WaitIdle();

    public:
        Thread(const Thread&) = delete;
        Thread& operator=(const Thread&) = delete;
    };
} // namespace Pierre
