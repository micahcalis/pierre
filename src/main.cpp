#include "Rendering/Renderer.hpp"

using namespace Pierre;

int main()
{
    try
    {
        RendererConfig rendererConfig{};
        rendererConfig.bezierConfig.numCurves = 10;
        rendererConfig.WindowMode = WindowMode::Windowed;
        rendererConfig.PresentMode = PresentMode::Synced;
        Renderer renderer(rendererConfig);
        renderer.RenderLoop();
    } catch (const std::exception& exc)
    {
        std::cerr << exc.what() << "\n";
    }

    return EXIT_SUCCESS;
}
