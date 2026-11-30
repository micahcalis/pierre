#pragma once

#include "Core.hpp"
#include "tigr.h"

namespace Pierre
{
    enum class WindowMode
    {
        Fullscreen,
        Windowed
    };

    struct WindowConfig
    {
        uint Width = 1;
        uint Height = 1;
        WindowMode Mode = WindowMode::Windowed;
    };

    struct WindowEvents
    {
        bool Resized{};
        bool KeyPressed{};
        bool KeyHeld{};
        TKey Key = TK_ESCAPE;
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
        void PollEvents(WindowEvents& outEvents);
        void Present(const void* data, const size_t size);

        [[nodiscard]] uint GetWidth() const { return width; }
        [[nodiscard]] uint GetHeight() const { return height; }

    private:
        void CreateWindow(const WindowConfig& config);
    };
} // namespace Pierre
