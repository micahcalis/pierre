#include "Renderer.hpp"

namespace Pierre
{
    Renderer::Renderer(const RendererConfig& config)
    {
        InitializeWindow(config);
        InitializeScreenBuffers(config);
        InitializeRenderPipeline(config);
    }

    void Renderer::RenderLoop()
    {
        while (!window->ShouldClose())
        {
            WindowEvents events{};
            events.Key = TK_SPACE;

            window->PollEvents(events);
            screenBuffer->ReallocateIfNeeded(window->GetWidth(), window->GetHeight());
            RenderContext renderContext = GetRenderContext();
            renderPipeline->Execute(renderContext);
            window->Present(screenBuffer->GetData(), screenBuffer->GetAllocationSize());
        }
    }

    void Renderer::InitializeWindow(const RendererConfig& config)
    {
        WindowConfig windowConfig{};
        windowConfig.Width = config.Width;
        windowConfig.Height = config.Height;
        windowConfig.Mode = config.WindowMode;

        window = std::make_unique<Window>(windowConfig);
    }

    void Renderer::InitializeScreenBuffers(const RendererConfig& config)
    {
        screenBuffer = std::make_unique<ColorBuffer>(config.Width,
            config.Height,
            config.ScreenClearColor);
    }

    void Renderer::InitializeRenderPipeline(const RendererConfig& config)
    {
        threadPool = std::make_unique<ThreadPool>(config.threadCount);
        renderPipeline = std::make_unique<RenderPipeline>(threadPool.get());
    }

    RenderContext Renderer::GetRenderContext() const
    {
        return {
            .ScreenBuffer = screenBuffer.get(),
            .ScreenWidth = screenBuffer->GetWidth(),
            .ScreenHeight = screenBuffer->GetHeight()};
    }
} // namespace Pierre
