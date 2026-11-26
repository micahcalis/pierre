#pragma once

#include <functional>
#include <cstdint>

namespace Beer
{
    using std::move_only_function;
    typedef uint32_t JobPriority;

    struct Job
    {
    public:
        mutable move_only_function<void()> Func;
        JobPriority Priority;

    public:
        Job(move_only_function<void()> func, JobPriority priority)
            : Func(std::move(func)), Priority(priority)
        {
        }

        bool operator<(const Job& other) const
        {
            return this->Priority < other.Priority;
        }
    };
} // namespace Beer
