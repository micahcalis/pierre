#pragma once

#include "Core.hpp"

namespace Pierre
{
    class Counter
    {
    private:
        atomic_uint counter{};

    public:
        Counter(const uint start = 0);
        uint AddAtomic(uint value, memory_order order = memory_order::acq_rel);
        uint SubAtomic(uint value, memory_order order = memory_order::acq_rel);
        [[nodiscard]] uint ReadAtomic(memory_order order = memory_order::acquire) const;
        void Reset();
        void Wait();

        Counter(const Counter&) = delete;
        Counter& operator=(const Counter&) = delete;

        Counter(Counter&&) = delete;
        Counter& operator=(Counter&&) = delete;
    };
} // namespace Pierre
