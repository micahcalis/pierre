#include "Window.hpp"

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #define NOMINMAX
    #include <Windows.h>
#endif

namespace Pierre
{
    static const string_view PIERRE_TITLE = "Pierre";

    Window::Window(const WindowConfig& config)
    {
        PierreCreateWindow(config);
    }

    Window::~Window()
    {
        tigrFree(window);
    }

    bool Window::ShouldClose() const
    {
        return tigrClosed(window);
    }

    void Window::PollEvents(WindowEvents& outEvents)
    {
        tigrUpdate(window);

        const uint currentWidth = static_cast<uint>(window->w);
        const uint currentHeight = static_cast<uint>(window->h);

        if (currentWidth != width || currentHeight != height)
        {
            outEvents.Resized = true;
            width = currentWidth;
            height = currentHeight;
        }

        outEvents.KeyPressed = tigrKeyDown(window, outEvents.Key);
        outEvents.KeyHeld = tigrKeyHeld(window, outEvents.Key);
    }

    void Window::PierreCreateWindow(const WindowConfig& config)
    {
        if (config.Width == 0 || config.Height == 0)
        {
            RenderingError("Can't create Window with Width: {} and Height: {}!",
                config.Width,
                config.Height);
        }

        int flags = TIGR_AUTO;

        if (config.WindowMode == WindowMode::Fullscreen)
            flags |= TIGR_FULLSCREEN;

        window = tigrWindow(config.Width, config.Height, PIERRE_TITLE.data(), flags);
        SetVSync(config.PresentMode);

        if (window == nullptr)
        {
            RenderingError("Tigr Failed to create Window!");
        }
    }

    void Window::Present(const void* data, const size_t size)
    {
        size_t windowSize = (size_t)(window->w * window->h) * sizeof(TPixel);
        size_t copySize = std::min(size, windowSize);
        memcpy(window->pix, data, copySize);
    }

    void Window::DebugLog(const string& log)
    {
        tigrPrint(window, tfont, 10, 10, tigrRGB(0xff, 0xff, 0xff), log.c_str());
    }

    void Window::SetVSync(const PresentMode mode)
    {
#ifdef _WIN32
        using PFNWGLSWAPINTERVALEXTPROC = BOOL(WINAPI*)(int);
        auto wglSwapIntervalEXT = reinterpret_cast<PFNWGLSWAPINTERVALEXTPROC>(
            wglGetProcAddress("wglSwapIntervalEXT"));

        if (wglSwapIntervalEXT != nullptr)
        {
            wglSwapIntervalEXT(mode == PresentMode::Synced ? 1 : 0);
        }
#endif
    }
} // namespace Pierre
