#pragma once

#include "Core.hpp"

namespace Pierre
{
    class Counter
    {
    private:
        atomic_uint counter{};

    public:
        Counter();
        uint AddAtomic(uint value);
        uint SubAtomic(uint value);
        uint ReadAtomic() const;
        void Reset();
        void Wait();
    };
} // namespace Pierre
