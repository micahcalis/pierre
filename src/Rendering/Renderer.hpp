#pragma once

#include "Core.hpp"
#include "Window.hpp"
#include "FrameBuffer.hpp"
#include "RenderPipeline.hpp"
#include "PerformanceTracker.hpp"
#include "Pipelines/BezierPipeline.hpp"
#include "Geometry/Modules/Math.hpp"

namespace Pierre
{
    struct RendererConfig
    {
        uint Width = 640;
        uint Height = 480;
        WindowMode WindowMode = WindowMode::Windowed;
        PresentMode PresentMode = PresentMode::Uncapped;
        Color ScreenClearColor = {0, 0, 0, 0};
        uint threadCount = 0;
        bool trackPerformance = true;
        BezierPipelineConfig bezierConfig{};
    };

    class Renderer
    {
    private:
        RendererConfig cachedConfig{};
        unique_ptr<Window> window = nullptr;
        unique_ptr<ColorBuffer> screenBuffer = nullptr;
        unique_ptr<ThreadPool> threadPool = nullptr;
        unique_ptr<IRenderPipeline> renderPipeline = nullptr;
        unique_ptr<PerformanceTracker> performanceTracker = nullptr;
        string performanceLog = "";

    public:
        Renderer(const RendererConfig& config);
        void RenderLoop();

    private:
        void InitializeThreadpool(const RendererConfig& config);
        void InitializeWindow(const RendererConfig& config);
        void InitializeScreenBuffers(const RendererConfig& config);
        void InitializeRenderPipeline(const RendererConfig& config);
        [[nodiscard]] FrameData GetFrameData() const;
        void NewSeed();
    };
} // namespace Pierre
