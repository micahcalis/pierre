#pragma once

#include "Core.hpp"
#include "MultiThreading/Dispatch.hpp"
#include "../FrameBuffer.hpp"

namespace Pierre
{
    template<typename T>
    concept RenderModuleTraits = requires {
        typename T::Derived;
        typename T::Context;
        typename T::PipelineData;
    };

    template<RenderModuleTraits Traits>
    class RenderStageModule
    {
    public:
        using Derived = typename Traits::Derived;
        using Context = typename Traits::Context;
        using PipelineData = typename Traits::PipelineData;

        template<DispatcherSize size>
        CallbackLatch& QueueRenderModule(Context& context,
            Dispatcher<size>* dispatcher,
            const JobPriority jobPriority) const
        {
            const auto* self = static_cast<const Derived*>(this);

            DispatchConfig<Context> config{};
            config.ContextP = &context;
            config.GroupSize = self->GetGroupSize(context);
            config.TaskCount = self->GetTaskCount(context);
            config.Priority = jobPriority;

            config.DispatchFunc = [self](const DispatchArgs& args, const Context& ctxt) -> void {
                PipelineData data{};
                self->Main(args, ctxt, data);
            };

            return dispatcher->Dispatch(config);
        }

        void Main(const DispatchArgs& args,
            const Context& context) const;

        uint GetGroupSize(const Context& context) const;
        uint GetTaskCount(const Context& context) const;
    };

    struct FragmentContext
    {
        uvec2 DestDimensions{};
        TileSize DestTileSize{};
    };

    template<typename T>
    concept FragmentModuleTraits = RenderModuleTraits<T>
        && requires(typename T::VertexOut v) {
               typename T::Pixel;
               requires std::same_as<typename T::PipelineData, typename T::VertexOut>;
               v.PixelPos;
               requires std::same_as<decltype(v.PixelPos), uvec2>;
               requires std::derived_from<typename T::Context, FragmentContext>;
           };

#define PIERRE_FRAG_TRAITS(TraitsName, ModuleClass, PixelType, VertexOutType, ContextType) \
    class ModuleClass;                                                                     \
    struct TraitsName                                                                      \
    {                                                                                      \
        using Derived = ModuleClass;                                                       \
        using Pixel = PixelType;                                                           \
        using VertexOut = VertexOutType;                                                   \
        using PipelineData = VertexOutType;                                                \
        using Context = ContextType;                                                       \
    };

    static const uint FRAG_TILES_PER_GROUP = 4;

    template<FragmentModuleTraits Traits>
    class FragmentModule : public RenderStageModule<Traits>
    {
    public:
        using VertexOut = typename Traits::VertexOut;
        using Pixel = typename Traits::Pixel;
        using Context = typename RenderStageModule<Traits>::Context;
        using Derived = typename RenderStageModule<Traits>::Derived;

        Pixel Frag(const Context& context,
            const VertexOut& vertexOut) const;

        FrameBuffer<Pixel>* GetDestination(const Context& context) const;

        void Main(const DispatchArgs& args,
            const Context& context,
            VertexOut& vertexOut) const
        {
            const auto& self = static_cast<const Derived&>(*this);
            FrameBuffer<Pixel>* dest = self.GetDestination(context);

            uint startX;
            uint startY;
            uint endX;
            uint endY;

            FrameBuffer<Pixel>::GroupLoopStartEnd(context.DestDimensions.x,
                context.DestDimensions.y,
                context.DestTileSize,
                args.threadId,
                startX,
                startY,
                endX,
                endY);

            for (uint y = startY; y < endY; ++y)
            {
                for (uint x = startX; x < endX; ++x)
                {
                    vertexOut.PixelPos = glm::uvec2(x, y);
                    dest->SetPixel(x, y, self.Frag(context, vertexOut));
                }
            }
        }

        uint GetGroupSize(const Context& context) const
        {
            return FRAG_TILES_PER_GROUP;
        }

        uint GetTaskCount(const Context& context) const
        {
            return FrameBuffer<Pixel>::GetTaskCount(context.DestDimensions.x,
                context.DestDimensions.y,
                context.DestTileSize);
        }
    };
} // namespace Pierre
