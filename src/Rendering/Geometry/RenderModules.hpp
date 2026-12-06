#pragma once

#include "Core.hpp"
#include "MultiThreading/Dispatch.hpp"
#include "../FrameBuffer.hpp"
#include "../StructuredBuffer.hpp"

namespace Pierre
{
    template<typename T>
    concept RenderModuleTraits = requires {
        typename T::Derived;
        typename T::Context;
    };

    template<RenderModuleTraits Traits>
    class RenderStageModule
    {
    public:
        using Derived = typename Traits::Derived;
        using Context = typename Traits::Context;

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
                self->Main(args, ctxt);
            };

            return dispatcher->Dispatch(config);
        }

        void Main(const DispatchArgs& args,
            const Context& context) const;

        uint GetGroupSize(const Context& context) const;
        uint GetTaskCount(const Context& context) const;
    };

    struct VertexContext
    {
        uint NumVertices{};
        uint VertexGroupSize{};
    };

    template<typename T>
    concept VertexModuleTraits = RenderModuleTraits<T>
        && requires(typename T::VertexIn vi, typename T::VertexOut vo) {
               vi.PositionOS;
               requires std::same_as<decltype(vi.PositionOS), vec3>;
               vo.PositionCS;
               requires std::same_as<decltype(vo.PositionCS), vec4>;
               requires std::derived_from<typename T::Context, VertexContext>;
           };

#define PIERRE_VERT_TRAITS(TraitsName, ModuleClass, VertexOutType, VertexInType, ContextType) \
    class ModuleClass;                                                                        \
    struct TraitsName                                                                         \
    {                                                                                         \
        using Derived = ModuleClass;                                                          \
        using VertexOut = VertexOutType;                                                      \
        using VertexIn = VertexInType;                                                        \
        using Context = ContextType;                                                          \
    };

    template<VertexModuleTraits Traits>
    class VertexModule : public RenderStageModule<Traits>
    {
    public:
        using VertexIn = typename Traits::VertexIn;
        using VertexOut = typename Traits::VertexOut;
        using Context = typename RenderStageModule<Traits>::Context;
        using Derived = typename RenderStageModule<Traits>::Derived;

        VertexOut Vert(const Context& context,
            const VertexIn& vertexIn) const;

        StructuredBuffer<VertexIn>* GetInputBuffer(const Context& context) const;
        StructuredBuffer<VertexOut>* GetOutputBuffer(const Context& context) const;

        void Main(const DispatchArgs& args,
            const Context& context) const
        {
            const auto& self = static_cast<const Derived&>(*this);

            const StructuredBuffer<VertexIn>* src = self.GetInputBuffer(context);
            StructuredBuffer<VertexOut>* dest = self.GetOutputBuffer(context);

            const VertexIn& input = src->GetElement(args.threadId);
            dest->SetElement(args.threadId, self.Vert(context, input));
        }

        uint GetGroupSize(const Context& context) const
        {
            return context.VertexGroupSize;
        }

        uint GetTaskCount(const Context& context) const
        {
            return context.NumVertices;
        }
    };

    struct ScreenAABB
    {
        ivec2 Min{1, 1};
        ivec2 Max{0, 0};

        constexpr bool IsValid() const
        {
            return Min.x <= Max.x && Min.y <= Max.y;
        }
    };

    enum class GeometryType : uint
    {
        Triangle = 3,
        Bezier = 4
    };

    template<typename T, GeometryType GeomType>
    concept GeometryModuleTraits = RenderModuleTraits<T>
        && requires(typename T::GeometryIn gi, typename T::GeometryOut go) {
               gi.PositionCS;
               requires std::same_as<decltype(gi.PositionCS), vec4>;
               go.Vertices;
               requires std::same_as<decltype(go.Vertices), array<typename T::GeometryIn, std::to_underlying(GeomType)>>;
               go.AABB;
               requires std::same_as<decltype(go.AABB), ScreenAABB>;
               requires std::derived_from<typename T::Context, VertexContext>;
           };

#define PIERRE_GEOM_TRAITS(TraitsName, ModuleClass, GeometryOutType, GeometryInType, ContextType) \
    class ModuleClass;                                                                            \
    struct TraitsName                                                                             \
    {                                                                                             \
        using Derived = ModuleClass;                                                              \
        using GeometryOut = GeometryOutType;                                                      \
        using GeometryIn = GeometryInType;                                                        \
        using Context = ContextType;                                                              \
    };

    static const uint GEOM_LISTS_PER_GROUP = 32;

    template<GeometryType GeomType, GeometryModuleTraits<GeomType> Traits>
    class GeometryModule : public RenderStageModule<Traits>
    {
    public:
        using GeometryIn = typename Traits::GeometryIn;
        using GeometryOut = typename Traits::GeometryOut;
        using Context = typename RenderStageModule<Traits>::Context;
        using Derived = typename RenderStageModule<Traits>::Derived;
        using GeomVertices = array<GeometryIn, std::to_underlying(GeomType)>;

        GeometryOut Geom(const Context& context,
            const GeomVertices& vertices) const;

        StructuredBuffer<GeometryIn>* GetInputBuffer(const Context& context) const;
        StructuredBuffer<GeometryOut>* GetOutputBuffer(const Context& context) const;

        void Main(const DispatchArgs& args,
            const Context& context) const
        {
            const auto& self = static_cast<const Derived&>(*this);

            const StructuredBuffer<GeometryIn>* src = self.GetInputBuffer(context);
            StructuredBuffer<GeometryOut>* dest = self.GetOutputBuffer(context);

            GeomVertices vertices{};
            uint startIndex = args.threadId * std::to_underlying(GeomType);
            for (uint i = 0; i < vertices.size(); i++)
            {
                vertices[i] = src->GetElement(startIndex + i);
            }

            dest->SetElement(args.threadId, self.Geom(context, vertices));
        }

        uint GetGroupSize(const Context& context) const
        {
            return GEOM_LISTS_PER_GROUP;
        }

        uint GetTaskCount(const Context& context) const
        {
            return context.NumVertices / std::to_underlying(GeomType);
        }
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
            const Context& context) const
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
                    // TEMPORARY: SHOULD GET FROM INPUT BUFFER
                    VertexOut vertexOut{};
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
