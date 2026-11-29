#pragma once

#include "Core.hpp"
#include "Counter.hpp"

namespace Pierre
{
    class CallbackLatch
    {
    private:
        Counter counter{};
        function<void()> callback = nullptr;
        atomic_bool complete = false;

    public:
        CallbackLatch(const uint startCount,
            function<void()> callback = nullptr);

        void CountDown();
        void Wait() const;

        CallbackLatch(const CallbackLatch&) = delete;
        CallbackLatch& operator=(const CallbackLatch&) = delete;
    };
} // namespace Pierre
