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

            if (performanceTracker)
                performanceTracker->Start();

            window->PollEvents(events);

            if (performanceTracker)
                performanceTracker->MarkTimeStamp("Polling");

            screenBuffer->ReallocateIfNeeded(window->GetWidth(), window->GetHeight());
            RenderContext renderContext = GetRenderContext();
            renderPipeline->Execute(renderContext);

            if (performanceTracker)
                performanceTracker->MarkTimeStamp("Render Loop");

            window->Present(screenBuffer->GetData(), screenBuffer->GetAllocationSize());

            if (performanceTracker)
                performanceTracker->MarkTimeStamp("Present");

            if (performanceTracker)
            {
                string format;
                performanceTracker->FrameReset(format);

                if (format != "")
                    performanceLog = format;

                window->DebugLog(performanceLog);
            }
        }
    }

    void Renderer::InitializeWindow(const RendererConfig& config)
    {
        WindowConfig windowConfig{};
        windowConfig.Width = config.Width;
        windowConfig.Height = config.Height;
        windowConfig.WindowMode = config.WindowMode;
        windowConfig.PresentMode = config.PresentMode;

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

        if (config.trackPerformance)
            performanceTracker = std::make_unique<PerformanceTracker>(500.0f);
    }

    RenderContext Renderer::GetRenderContext() const
    {
        RenderContext context;
        context.ScreenBuffer = screenBuffer.get();
        context.DestDimensions = uvec2(screenBuffer->GetWidth(), screenBuffer->GetHeight());
        context.DestTileSize = screenBuffer->GetTileSize();

        return context;
    }
} // namespace Pierre
