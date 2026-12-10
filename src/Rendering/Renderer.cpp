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

        vector<TestVertexIn> vertices = {
            {vec3(0.0f, 0.5f, 2.0f), vec3(1.0f, 0.0f, 0.0f)},
            {vec3(0.5f, -0.5f, 2.0f), vec3(0.0f, 1.0f, 0.0f)},
            {vec3(-0.5f, -0.5f, 2.0f), vec3(0.0f, 0.0f, 1.0f)}};

        meshInputBuffer = std::make_unique<StructuredBuffer<TestVertexIn>>(vertices.data(),
            (uint)vertices.size(),
            TestVertexIn());

        vertexBuffer = std::make_unique<StructuredBuffer<TestVertexOut>>((uint)vertices.size(),
            TestVertexOut());

        uint geomCount = (uint)vertices.size() / std::to_underlying(GeometryType::Triangle);
        geometryBuffer = std::make_unique<StructuredBuffer<TestGeomOut>>(geomCount,
            TestGeomOut());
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
        context.MeshBuffer = meshInputBuffer.get();
        context.VertexBuffer = vertexBuffer.get();
        context.GeometryBuffer = geometryBuffer.get();
        context.NumVertices = vertexBuffer->GetElementCount();
        context.VertexGroupSize = 3;

        const auto time = std::chrono::high_resolution_clock::now();
        static const auto startTime = std::chrono::steady_clock::now();
        const auto now = std::chrono::steady_clock::now();
        context.Time = Seconds(now - startTime).count();

        context.Camera = Camera(context.DestDimensions,
            vec3(0),
            vec3(0, -0.4f, 1));

        return context;
    }
} // namespace Pierre
