#pragma once

#include "Core.hpp"
#include "Geometry/RenderModules.hpp"
#include "Camera.hpp"
#include "MultiThreading/Dispatch.hpp"

namespace Pierre
{
    struct FrameData
    {
        ColorBuffer* ScreenBuffer = nullptr;
        Camera Camera{};
        float Time = 0.0f;
    };

    template<DispatcherSize MAX_DISPATCHES>
    struct FrameParams : FrameData
    {
        Dispatcher<MAX_DISPATCHES>* Dispatcher = nullptr;
    };

    template<DispatcherSize MAX_DISPATCHES>
    class IGeometryPipeline
    {
    public:
        using TFrameParams = FrameParams<MAX_DISPATCHES>;

        virtual ~IGeometryPipeline() = default;
        virtual void Render(const TFrameParams& frame) = 0;
    };

    template<typename Context, DispatcherSize MAX_DISPATCHES>
    class GeometryPipeline : public IGeometryPipeline<MAX_DISPATCHES>
    {
    public:
        using TContext = Context;
        using TFrameParams = FrameParams<MAX_DISPATCHES>;
        using TDispatcher = Dispatcher<MAX_DISPATCHES>;

    protected:
        virtual TContext GetContext(const TFrameParams& frame) = 0;

        static TContext CreateBaseContext(const TFrameParams& frame)
        {
            TContext context{};
            if constexpr (requires { context.ScreenBuffer; })
                context.ScreenBuffer = frame.ScreenBuffer;
            if constexpr (requires { context.Camera; })
                context.Camera = frame.Camera;
            if constexpr (requires { context.Time; })
                context.Time = frame.Time;
            return context;
        }

        template<typename Module>
        static void RunStage(const Module& module,
            TContext& context,
            TDispatcher* dispatcher,
            const JobPriority priority)
        {
            CallbackLatch& latch = module.template QueueRenderModule<MAX_DISPATCHES>(
                context,
                dispatcher,
                priority);

            latch.Wait();
        }
    };
} // namespace Pierre
