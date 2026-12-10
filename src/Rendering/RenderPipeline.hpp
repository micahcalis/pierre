#pragma once

#include "Core.hpp"
#include "MultiThreading/ThreadPool.hpp"
#include "MultiThreading/Dispatch.hpp"
#include "Geometry/Modules/TriangleModules.hpp"

namespace Pierre
{
    class RenderPipeline
    {
    private:
        unique_ptr<Dispatcher<DispatcherSize::S512>> dispatcher = nullptr;

    public:
        RenderPipeline(ThreadPool* threadPool);
        void Execute(RenderContext& context);
    };
} // namespace Pierre
