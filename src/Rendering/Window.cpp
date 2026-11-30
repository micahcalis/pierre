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
        if (window->w != width && window->h != height)
        {
            outEvents.Resized = true;
            width = static_cast<uint>(window->w);
            height = static_cast<uint>(window->h);
        }

        outEvents.KeyPressed = tigrKeyDown(window, outEvents.Key);
        outEvents.KeyHeld = tigrKeyHeld(window, outEvents.Key);

        tigrClear(window, tigrRGB(0x00, 0x00, 0x00));
        tigrUpdate(window);
    }

    void Window::CreateWindow(const WindowConfig& config)
    {
        if (config.Width == 0 || config.Height == 0)
        {
            RenderingError("Can't create with Width: {} and Height: {}!",
                config.Width,
                config.Height);
        }

        int flags = config.Mode == WindowMode::Windowed ? TIGR_FIXED : TIGR_FULLSCREEN;

        std::println("Creating window ({}x{}), flags = {}", config.Width, config.Height, flags);
        window = tigrWindow(config.Width, config.Height, PIERRE_TITLE.data(), flags);

        window = tigrWindow(config.Width, config.Height, PIERRE_TITLE.data(), flags);

        if (window == nullptr)
        {
            RenderingError("Tigr Failed to create Window!");
        }
    }

} // namespace Pierre
