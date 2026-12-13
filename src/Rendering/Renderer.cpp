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

        const float w = static_cast<float>(config.Width);
        const float h = static_cast<float>(config.Height);

        vector<TestVertexIn> vertices = {
            // 1. Sweeping S-curve
            {vec3(-0.75f, -0.55f, 0.012f), vec3(0.05f, 0.85f, 1.00f)},
            {vec3(-0.40f, 0.85f, 0.060f), vec3(0.45f, 0.25f, 1.00f)},
            {vec3(0.40f, -0.85f, 0.060f), vec3(1.00f, 0.20f, 0.65f)},
            {vec3(0.75f, 0.55f, 0.012f), vec3(1.00f, 0.85f, 0.20f)},

            // 2. Self-crossing loop
            {vec3(-0.50f, 0.30f, 0.015f), vec3(0.10f, 1.00f, 0.55f)},
            {vec3(0.70f, 0.75f, 0.038f), vec3(0.20f, 0.90f, 0.95f)},
            {vec3(-0.70f, 0.75f, 0.038f), vec3(0.95f, 0.95f, 0.30f)},
            {vec3(0.50f, 0.30f, 0.015f), vec3(1.00f, 0.35f, 0.25f)},

            // 3. Collinear horizontal bar
            {vec3(-0.60f, -0.80f, 0.008f), vec3(1.00f, 1.00f, 1.00f)},
            {vec3(-0.20f, -0.80f, 0.026f), vec3(0.65f, 0.85f, 1.00f)},
            {vec3(0.20f, -0.80f, 0.026f), vec3(0.35f, 0.65f, 1.00f)},
            {vec3(0.60f, -0.80f, 0.008f), vec3(0.15f, 0.45f, 1.00f)},
        };
        meshInputBuffer = std::make_unique<StructuredBuffer<TestVertexIn>>(vertices.data(),
            (uint)vertices.size(),
            TestVertexIn());

        vertexBuffer = std::make_unique<StructuredBuffer<TestVertexOut>>((uint)vertices.size(),
            TestVertexOut());

        uint geomCount = (uint)vertices.size() / std::to_underlying(GeometryType::Bezier);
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
