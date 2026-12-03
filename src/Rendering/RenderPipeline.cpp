#include "RenderPipeline.hpp"

namespace Pierre
{
    RenderPipeline::RenderPipeline(ThreadPool* threadPool)
        : dispatcher(std::make_unique<Dispatcher<DispatcherSize::S512>>(threadPool))
    {
    }

    static void TestFakeShader(const DispatchArgs& args, const RenderContext& context)
    {
        uint x;
        uint y;
        ColorBuffer::ExpandIndex(args.threadId, context.DestDimensions.x, x, y);
        float u = static_cast<float>(x) / static_cast<float>(context.DestDimensions.x);
        float v = 1.0f - static_cast<float>(y) / static_cast<float>(context.DestDimensions.y);

        context.ScreenBuffer->SetPixel(x, y, Color::FromNormalizedFloatingPoint({u, v, 0, 0}));
    }

    void RenderPipeline::Execute(RenderContext& context)
    {
        context.ScreenBuffer->Clear();

        // DispatchConfig<RenderContext> config{};
        // config.ContextP = &context;
        // config.DispatchFunc = [](const DispatchArgs& args, const RenderContext& ctxt) -> void {
        //     TestFakeShader(args, ctxt);
        // };

        // config.GroupSize = 32 * 32;
        // config.TaskCount = context.ScreenBuffer->GetPixelCount();
        // config.Priority = JobPriority::High;

        // auto& latch = dispatcher->Dispatch<RenderContext>(config);

        TestFragModule module{};

        CallbackLatch& latch = module.QueueRenderModule<DispatcherSize::S512>(context,
            dispatcher.get(),
            JobPriority::High);

        latch.Wait();
    }
} // namespace Pierre
