#pragma once

#include "Core.hpp"

namespace Pierre
{
    static const uint NUM_JOB_PRIORITIES = 7;

    enum class JobPriority : uint
    {
        Top = 6,
        High = 5,
        MediumHigh = 4,
        Medium = 3,
        MediumLow = 2,
        Low = 1,
        Bottom = 0,
    };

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
