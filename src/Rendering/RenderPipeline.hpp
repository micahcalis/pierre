#pragma once

#include "Core.hpp"
#include "MultiThreading/ThreadPool.hpp"
#include "MultiThreading/Dispatch.hpp"
#include "GeometryPipeline.hpp"

namespace Pierre
{
    class IRenderPipeline
    {
    public:
        virtual ~IRenderPipeline() = default;
        virtual void Execute(const FrameData& frame) = 0;
    };

    template<DispatcherSize MAX_DISPATCHES>
    class RenderPipeline final : public IRenderPipeline
    {
    public:
        using GeometryPipelineList = vector<unique_ptr<IGeometryPipeline<MAX_DISPATCHES>>>;

    private:
        unique_ptr<Dispatcher<MAX_DISPATCHES>> dispatcher = nullptr;
        GeometryPipelineList geometryPipelines{};

    public:
        RenderPipeline(ThreadPool* threadPool,
            GeometryPipelineList pipelines)
            : dispatcher(std::make_unique<Dispatcher<MAX_DISPATCHES>>(threadPool))
            , geometryPipelines(std::move(pipelines))
        {
        }

        void Execute(const FrameData& frame) override
        {
            frame.ScreenBuffer->Clear();

            const FrameParams<MAX_DISPATCHES> params{frame, dispatcher.get()};

            for (const auto& pipeline : geometryPipelines)
            {
                pipeline->Render(params);
            }
        }
    };
} // namespace Pierre
