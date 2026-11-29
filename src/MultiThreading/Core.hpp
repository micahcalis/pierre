#pragma once

#include <thread>
#include <memory>
#include <vector>
#include <cstdint>
#include <print>
#include <stdexcept>
#include <mutex>
#include <functional>
#include <condition_variable>
#include <queue>
#include <future>
#include <algorithm>
#include <functional>
#include <cstdint>
#include <cmath>
#include <numbers>
#include <iostream>
#include <array>

namespace Pierre
{
    using std::unique_ptr;
    using std::vector;
    using std::mutex;
    using std::jthread;
    using std::condition_variable;
    using std::function;
    using std::priority_queue;
    using uint = std::uint32_t;
    using std::function;
    using std::move_only_function;
    using atomic_uint = std::atomic_uint32_t;
    using atomic_bool = std::atomic_bool;
    using std::memory_order;
    using std::array;

    template<class... Args>
    inline static void ThreadPoolError(std::format_string<Args...> fmt, Args&&... args)
    {
        throw std::runtime_error("[THREADPOOL ERROR] " + std::format(fmt, std::forward<Args>(args)...));
    }
} // namespace Pierre
