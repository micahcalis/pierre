#pragma once

#include "Core.hpp"
#include "tigr.h"

namespace Pierre
{
    enum class WindowMode
    {
        Fullwindow,
        Windowed
    };

    struct WindowConfig
    {
        uint Width = 1;
        uint Height = 1;
        WindowMode Mode = WindowMode::Windowed;
    };

    class Window
    {
    private:
        Tigr* window = nullptr;
        uint width = 1;
        uint height = 1;
        WindowMode mode{};

    public:
        Window(const WindowConfig& config);
        ~Window();
        bool ShouldClose() const;
        void PollEvents() const;

    private:
        void CreateWindow(const WindowConfig& config);
    };
} // namespace Pierre
