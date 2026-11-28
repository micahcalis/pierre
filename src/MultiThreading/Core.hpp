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

namespace Pierre
{
    using std::unique_ptr;
    using std::vector;
    using std::mutex;
    using std::thread;
    using std::condition_variable;
    using std::function;
    using std::priority_queue;
    typedef std::uint32_t uint;
    using std::move_only_function;
    typedef std::atomic_uint32_t atomic_uint;
} // namespace Pierre
