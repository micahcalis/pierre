#pragma once

#include "Core.hpp"

namespace Pierre
{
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
} // namespace Pierre
