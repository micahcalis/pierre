#include "Counter.hpp"

namespace Pierre
{
    Counter::Counter(const uint start)
        : counter(start)
    {
    }

    uint Counter::AddAtomic(uint value, memory_order order)
    {
        return counter.fetch_add(value, order);
    }

    uint Counter::SubAtomic(uint value, memory_order order)
    {
        uint prev = counter.fetch_sub(value, order);

        if (prev == value)
        {
            counter.notify_all();
        }

        return prev;
    }

    uint Counter::ReadAtomic(memory_order order) const
    {
        return counter.load(order);
    }

    void Counter::Reset()
    {
        const uint prev = counter.exchange(0, memory_order::release);

        if (prev != 0)
        {
            counter.notify_all();
        }
    }

    void Counter::Wait()
    {
        uint current;
        while ((current = ReadAtomic()) != 0)
        {
            counter.wait(current, memory_order::relaxed);
        }
    }
} // namespace Pierre
