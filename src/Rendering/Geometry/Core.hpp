#pragma once

#include <iostream>
#include <cstdint>
#include <array>
#include <algorithm>
#include "glm/glm.hpp"

namespace Pierre
{
    using uint = uint32_t;
    using std::array;
    using glm::vec2;
    using glm::vec3;
    using glm::vec4;
    using glm::uvec2;
    using glm::uvec3;
    using glm::uvec4;
    using glm::ivec2;
    using glm::ivec3;
    using glm::ivec4;
    using glm::mat2x2;
    using glm::mat3x3;
    using glm::mat4x4;
    using std::function;

    template<class... Args>
    inline static void GeometryError(std::format_string<Args...> fmt, Args&&... args)
    {
        throw std::runtime_error("[GEOMETRY ERROR] " + std::format(fmt, std::forward<Args>(args)...));
    }
} // namespace Pierre
