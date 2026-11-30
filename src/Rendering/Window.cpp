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

    void Window::PollEvents() const
    {
        tigrClear(window, tigrRGB(0x00, 0x00, 0x00));
        tigrPrint(window, tfont, 120, 110, tigrRGB(0xff, 0xff, 0xff), "Hello, world.");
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

        window = tigrWindow(config.Width, config.Height, PIERRE_TITLE.data(), TIGR_AUTO);

        if (window == nullptr)
        {
            RenderingError("Tigr Failed to create Window!");
        }
    }

} // namespace Pierre
