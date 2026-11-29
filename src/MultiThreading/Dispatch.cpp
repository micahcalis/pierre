#include "Dispatch.hpp"

namespace Pierre
{
    CallbackLatch::CallbackLatch(const uint startCount,
        function<void()> callback)
        : counter(startCount)
        , callback(callback)
    {
        if (startCount == 0)
        {
            if (this->callback)
                this->callback();

            complete.store(true, std::memory_order_release);
        }
    }

    void CallbackLatch::CountDown()
    {
        if (counter.SubAtomic(1) == 1)
        {
            if (callback != nullptr)
                callback();

            complete.store(true, std::memory_order_release);
            complete.notify_all();
        }
    }

    void CallbackLatch::Wait() const
    {
        while (!complete.load(std::memory_order_acquire))
        {
            complete.wait(false, std::memory_order_relaxed);
        }
    }
} // namespace Pierre
