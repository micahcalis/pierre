#include "Dispatch.hpp"

namespace Pierre
{
    void CallbackLatch::CountDown()
    {
        if (counter.SubAtomic(1) == 1)
        {
            if (callback != nullptr)
                callback();

            complete.store(true, memory_order::release);
            complete.notify_all();
        }
    }

    void CallbackLatch::Wait() const
    {
        while (!complete.load(memory_order::acquire))
        {
            complete.wait(false, memory_order::relaxed);
        }
    }

    void CallbackLatch::Reset(uint newCount,
        function<void()> newCallback)
    {
        if (newCount == 0)
        {
            ThreadPoolError("Can't reset Callback Latch with New Count 0!");
        }

        counter.Reset();
        complete.store(false, memory_order::release);
        callback = nullptr;

        counter.AddAtomic(newCount);
        callback = newCallback;
    }

    bool CallbackLatch::IsComplete() const
    {
        return complete.load(memory_order::acquire);
    }
} // namespace Pierre
