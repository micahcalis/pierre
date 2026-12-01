#pragma once

#include "Core.hpp"

namespace Pierre
{
    enum class JobPriority : uint8_t
    {
        Top = 6,
        High = 5,
        MediumHigh = 4,
        Medium = 3,
        MediumLow = 2,
        Low = 1,
        Bottom = 0,
    };

    constexpr uint8_t NUM_JOB_PRIORITIES = std::to_underlying(JobPriority::Top) + 1;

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
