#pragma once

#include <iostream>
#include <cstdint>
#include <string>
#include <print>

namespace Pierre
{
    using uint = uint32_t;
    using std::string;
    using std::string_view;

    template<class... Args>
    inline static void RenderingError(std::format_string<Args...> fmt, Args&&... args)
    {
        throw std::runtime_error("[RENDERING ERROR] " + std::format(fmt, std::forward<Args>(args)...));
    }
} // namespace Pierre
