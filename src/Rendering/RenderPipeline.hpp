#pragma once

#include "Core.hpp"
#include "FrameBuffer.hpp"
#include "MultiThreading/ThreadPool.hpp"
#include "MultiThreading/Dispatch.hpp"

namespace Pierre
{
    struct RenderContext
    {
        ColorBuffer* ScreenBuffer = nullptr;
        const uint ScreenWidth = 0;
        const uint ScreenHeight = 0;
    };

    class RenderPipeline
    {
    private:
        unique_ptr<Dispatcher<DispatcherSize::S512>> dispatcher = nullptr;

    public:
        RenderPipeline(ThreadPool* threadPool);
        void Execute(RenderContext& context);
    };
} // namespace Pierre
