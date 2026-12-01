#include "MultiThreading/Dispatch.hpp"
#include "Rendering/Renderer.hpp"

using namespace Pierre;

int main()
{
    try
    {
        RendererConfig rendererConfig{};
        rendererConfig.WindowMode = WindowMode::Fullscreen;
        Renderer renderer(rendererConfig);
        renderer.RenderLoop();
    } catch (const std::exception& exc)
    {
        std::cerr << exc.what() << "\n";
    }

    return EXIT_SUCCESS;
}
