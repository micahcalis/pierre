#include "Window.hpp"

namespace Pierre
{
    static const string_view PIERRE_TITLE = "Pierre";

    Window::Window(const WindowConfig& config)
    {
        CreateWindow(config);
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

    void Window::CreateWindow(const WindowConfig& config)
    {
        if (config.Width == 0 || config.Height == 0)
        {
            RenderingError("Can't create Window with Width: {} and Height: {}!",
                config.Width,
                config.Height);
        }

        int flags = TIGR_AUTO;

        if (config.Mode == WindowMode::Fullscreen)
            flags |= TIGR_FULLSCREEN;

        window = tigrWindow(config.Width, config.Height, PIERRE_TITLE.data(), flags);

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
} // namespace Pierre
