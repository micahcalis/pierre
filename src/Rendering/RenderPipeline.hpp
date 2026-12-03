#pragma once

#include "Core.hpp"
#include "FrameBuffer.hpp"
#include "MultiThreading/ThreadPool.hpp"
#include "MultiThreading/Dispatch.hpp"
#include "Geometry/RenderModules.hpp"

namespace Pierre
{
    struct TestVertexOut
    {
        uvec2 PixelPos{};
    };

    struct RenderContext : public FragmentContext
    {
        ColorBuffer* ScreenBuffer = nullptr;
    };

    PIERRE_FRAG_TRAITS(TestTraits, TestFragModule, Color, TestVertexOut, RenderContext)

    class TestFragModule : public FragmentModule<TestTraits>
    {
    public:
        Pixel Frag(const Context& context,
            const VertexOut& vertexOut) const
        {
            float u = static_cast<float>(vertexOut.PixelPos.x) / static_cast<float>(context.DestDimensions.x);
            float v = 1.0f - static_cast<float>(vertexOut.PixelPos.y) / static_cast<float>(context.DestDimensions.y);

            return Color::FromNormalizedFloatingPoint({u, v, 0, 0});
        }

        FrameBuffer<Pixel>* GetDestination(const Context& context) const
        {
            return context.ScreenBuffer;
        }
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
