#include "Renderer.hpp"

namespace Pierre
{
    Renderer::Renderer(const RendererConfig& config)
        : cachedConfig(config)
    {
        InitializeThreadpool(config);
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

            if (events.KeyPressed)
                NewSeed();

            if (performanceTracker)
                performanceTracker->MarkTimeStamp("Polling");

            screenBuffer->ReallocateIfNeeded(window->GetWidth(), window->GetHeight());
            FrameData frameData = GetFrameData();
            renderPipeline->Execute(frameData);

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

    void Renderer::InitializeThreadpool(const RendererConfig& config)
    {
        threadPool = std::make_unique<ThreadPool>(config.threadCount);
        if (config.trackPerformance)
            performanceTracker = std::make_unique<PerformanceTracker>();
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
        constexpr DispatcherSize DispatchSize = DispatcherSize::S512;

        RenderPipeline<DispatchSize>::GeometryPipelineList pipelines{};
        pipelines.push_back(std::make_unique<BezierPipeline>(config.bezierConfig));

        vec3 colorHash = Math::Hash13(95423, (int)config.bezierConfig.seed) * 0.5f;
        screenBuffer->SetClearColor(Color::FromNormalizedFloatingPoint({colorHash.r, colorHash.g, colorHash.b, 0.0f}));

        renderPipeline = std::make_unique<RenderPipeline<DispatchSize>>(
            threadPool.get(),
            std::move(pipelines));
    }

    FrameData Renderer::GetFrameData() const
    {
        const auto time = std::chrono::high_resolution_clock::now();
        static const auto startTime = std::chrono::steady_clock::now();
        const auto now = std::chrono::steady_clock::now();

        return FrameData{
            .ScreenBuffer = screenBuffer.get(),
            .Camera = Camera(uvec2(screenBuffer->GetWidth(), screenBuffer->GetHeight()),
                vec3(0),
                vec3(0, -0.4f, 1)),
            .Time = Seconds(now - startTime).count()};
    }

    void Renderer::NewSeed()
    {
        renderPipeline.reset();
        cachedConfig.bezierConfig.seed = RandomInt(0, 1e+6);
        InitializeRenderPipeline(cachedConfig);
    }
} // namespace Pierre
