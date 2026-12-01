#include "Rendering/Renderer.hpp"

using namespace Pierre;

int main()
{
    try
    {
        RendererConfig rendererConfig{};
        rendererConfig.WindowMode = WindowMode::Windowed;
        Renderer renderer(rendererConfig);
        renderer.RenderLoop();
    } catch (const std::exception& exc)
    {
        std::cerr << exc.what() << "\n";
    }

    return EXIT_SUCCESS;
}
