#pragma once

#include <iostream>
#include <cstdint>
#include <string>
#include <print>
#include <algorithm>
#include <array>

namespace Pierre
{
    using uint = uint32_t;
    using uint8 = uint8_t;
    using std::string;
    using std::string_view;
    using std::array;
    using std::unique_ptr;

    template<class... Args>
    inline static void RenderingError(std::format_string<Args...> fmt, Args&&... args)
    {
        throw std::runtime_error("[RENDERING ERROR] " + std::format(fmt, std::forward<Args>(args)...));
    }
} // namespace Pierre
