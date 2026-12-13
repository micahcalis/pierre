#pragma once

#include <iostream>
#include <cstdint>
#include <string>
#include <print>
#include <algorithm>
#include <array>
#include <vector>
#include <chrono>
#include <unordered_map>
#include "glm/glm.hpp"
#include <random>

namespace Pierre
{
    using uint = uint32_t;
    using uint8 = uint8_t;
    using std::string;
    using std::string_view;
    using std::array;
    using std::unique_ptr;
    using std::vector;
    using Clock = std::chrono::high_resolution_clock;
    using Milliseconds = std::chrono::duration<float, std::milli>;
    using Seconds = std::chrono::duration<float>;
    using Time = std::chrono::time_point<std::chrono::high_resolution_clock>;
    using std::unordered_map;
    using glm::vec3;
    using glm::mat4x4;
    using glm::uvec2;
    using glm::vec2;

    template<class... Args>
    inline static void RenderingError(std::format_string<Args...> fmt, Args&&... args)
    {
        throw std::runtime_error("[RENDERING ERROR] " + std::format(fmt, std::forward<Args>(args)...));
    }

    inline static int RandomInt(const int min, const int max)
    {
        static std::mt19937 rng{std::random_device{}()};
        std::uniform_int_distribution<int> dist(min, max);
        return dist(rng);
    }
} // namespace Pierre
