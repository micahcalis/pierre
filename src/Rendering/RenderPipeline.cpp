#include "RenderPipeline.hpp"

namespace Pierre
{
    RenderPipeline::RenderPipeline(ThreadPool* threadPool)
        : dispatcher(std::make_unique<Dispatcher<DispatcherSize::S512>>(threadPool))
    {
    }

    void RenderPipeline::Execute(RenderContext& context)
    {
        context.ScreenBuffer->Clear();

        TestVertModule vertModule{};
        CallbackLatch& vertLatch = vertModule.QueueRenderModule<DispatcherSize::S512>(context,
            dispatcher.get(),
            JobPriority::MediumLow);

        vertLatch.Wait();

        TestGeomModule geomModule{};
        CallbackLatch& geomLatch = geomModule.QueueRenderModule<DispatcherSize::S512>(context,
            dispatcher.get(),
            JobPriority::Low);

        geomLatch.Wait();

        TestFragModule fragModule{};
        CallbackLatch& fragLatch = fragModule.QueueRenderModule<DispatcherSize::S512>(context,
            dispatcher.get(),
            JobPriority::High);

        fragLatch.Wait();
    }
} // namespace Pierre
