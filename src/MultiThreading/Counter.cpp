#include "Counter.hpp"

namespace Pierre
{
    Counter::Counter()
        : counter(0)
    {
    }

    uint Counter::AddAtomic(uint value)
    {
        return counter.fetch_add(value, std::memory_order_acq_rel);
    }

    uint Counter::SubAtomic(uint value)
    {
        uint prev = counter.fetch_sub(value, std::memory_order_acq_rel);

        if (prev == value)
        {
            counter.notify_all();
        }

        return prev;
    }

    uint Counter::ReadAtomic() const
    {
        return counter.load(std::memory_order_acquire);
    }

    void Counter::Reset()
    {
        counter.store(0, std::memory_order_release);
    }

    void Counter::Wait()
    {
        uint current = ReadAtomic();

        while (current != 0)
        {
            counter.wait(current, std::memory_order_acquire);
            current = ReadAtomic();
        }
    }
} // namespace Pierre
