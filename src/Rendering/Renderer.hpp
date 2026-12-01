#pragma once

#include "Core.hpp"
#include "Window.hpp"
#include "FrameBuffer.hpp"
#include "RenderPipeline.hpp"

namespace Pierre
{
    struct RendererConfig
    {
        uint Width = 640;
        uint Height = 480;
        WindowMode WindowMode = WindowMode::Windowed;
        Color ScreenClearColor = {0, 0, 0, 0};
        uint threadCount = 0;
    };

    class Renderer
    {
    private:
        unique_ptr<Window> window = nullptr;
        unique_ptr<ColorBuffer> screenBuffer = nullptr;
        unique_ptr<ThreadPool> threadPool = nullptr;
        unique_ptr<RenderPipeline> renderPipeline = nullptr;

    public:
        Renderer(const RendererConfig& config);
        void RenderLoop();

    private:
        void InitializeWindow(const RendererConfig& config);
        void InitializeScreenBuffers(const RendererConfig& config);
        void InitializeRenderPipeline(const RendererConfig& config);
        [[nodiscard]] RenderContext GetRenderContext() const;
    };
} // namespace Pierre
