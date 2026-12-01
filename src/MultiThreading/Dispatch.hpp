#pragma once

#include "Core.hpp"
#include "Counter.hpp"
#include "ThreadPool.hpp"

namespace Pierre
{
    class alignas(64) CallbackLatch
    {
    private:
        Counter counter{};
        function<void()> callback = nullptr;
        atomic_bool complete = true;

    public:
        CallbackLatch() = default;
        void CountDown();
        void Wait() const;

        void Reset(const uint newCount,
            function<void()> newCallback = nullptr);

        bool IsComplete() const;

        CallbackLatch(const CallbackLatch&) = delete;
        CallbackLatch& operator=(const CallbackLatch&) = delete;
    };

    struct DispatchArgs
    {
        uint threadId = 0;
        uint groupId = 0;
        uint localId = 0;
    };

    template<typename Context>
    using DispatchFunc = function<void(const DispatchArgs& args, const Context& context)>;

    template<typename Context>
    struct DispatchConfig
    {
        DispatchFunc<Context> DispatchFunc = nullptr;
        Context* ContextP = nullptr;
        uint TaskCount{};
        uint GroupSize{};
        function<void()> Callback = nullptr;
        JobPriority Priority = JobPriority::Top;
    };

    enum class DispatcherSize : uint
    {
        S32 = 32,
        S64 = 64,
        S128 = 128,
        S256 = 256,
        S512 = 512,
        S1024 = 1024,
        S2046 = 2046
    };

    template<DispatcherSize MAX_DISPATCHES>
    class Dispatcher
    {
    private:
        ThreadPool* threadPool;
        array<CallbackLatch, (uint)MAX_DISPATCHES> latchCache{};
        atomic_uint nextLatch = 0;

    public:
        explicit Dispatcher(ThreadPool* threadPool)
            : threadPool(threadPool)
        {
        }

        template<typename Context>
        CallbackLatch& Dispatch(const DispatchConfig<Context>& config)
        {
            CallbackLatch& currentLatch = latchCache[nextLatch.fetch_add(1, memory_order::relaxed) % (uint)MAX_DISPATCHES];

            if (!currentLatch.IsComplete())
            {
                ThreadPoolError("Dispatcher Ran Out of Latch Slots (Max Dispatches = {})!",
                    (uint)MAX_DISPATCHES);
            }

            uint numGroups = CalculateNumGroups(config.TaskCount, config.GroupSize);
            currentLatch.Reset(numGroups, config.Callback);

            for (uint i = 0; i < numGroups; i++)
            {
                threadPool->EnqueueJob(config.Priority,
                    [func = config.DispatchFunc,
                        ctx = config.ContextP,
                        groupSize = config.GroupSize,
                        taskCount = config.TaskCount,
                        &currentLatch,
                        i]() {
                        ThreadGroupTask<Context>(func, *ctx, i, groupSize, taskCount);
                        currentLatch.CountDown(); });
            }

            return currentLatch;
        }

    private:
        template<typename Context>
        static inline void ThreadGroupTask(const DispatchFunc<Context>& dispatchFunc,
            const Context& context,
            const uint groupIndex,
            const uint groupSize,
            const uint taskCount)
        {
            DispatchArgs dispatchArgs(groupIndex * groupSize, groupIndex, 0);
            uint threadIter = std::min(groupSize, taskCount - dispatchArgs.threadId);

            for (uint i = 0; i < threadIter; i++)
            {
                dispatchFunc(dispatchArgs, context);

                dispatchArgs.threadId++;
                dispatchArgs.localId++;
            }
        }

        static inline uint CalculateNumGroups(const uint taskCount, const uint groupSize)
        {
            if (groupSize == 0)
            {
                ThreadPoolError("Can't Dispatch with a Group Size of 0!");
                return 0;
            }

            return (taskCount + groupSize - 1) / groupSize;
        }

    public:
        Dispatcher(const Dispatcher<MAX_DISPATCHES>&) = delete;
        Dispatcher& operator=(const Dispatcher<MAX_DISPATCHES>&) = delete;
    };
} // namespace Pierre
