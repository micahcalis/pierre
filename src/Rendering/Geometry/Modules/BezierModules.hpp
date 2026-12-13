#pragma once

#include "../RenderModules.hpp"
#include "Math.hpp"
#include "../Core.hpp"
#include "../../Camera.hpp"

namespace Pierre
{
    struct BezierVertexIn
    {
        vec3 PositionOS{};
        vec3 Color{};
    };

    struct BezierVertexOut
    {
        vec4 PositionCS{};
        float RadiusCS{};
        vec3 Color{};
    };

    struct BezierGeomOut
    {
        ScreenAABB AABB{};
        array<BezierVertexOut, std::to_underlying(GeometryType::Bezier)> Vertices{};
    };

    struct RenderContext : public FragmentContext
        , public VertexContext
    {
        ColorBuffer* ScreenBuffer = nullptr;
        StructuredBuffer<BezierVertexIn>* MeshBuffer = nullptr;
        StructuredBuffer<BezierVertexOut>* VertexBuffer = nullptr;
        StructuredBuffer<BezierGeomOut>* GeometryBuffer = nullptr;
        float Time{};
        Camera Camera{};
    };

    PIERRE_VERT_TRAITS(TestVertTraits, TestVertModule, BezierVertexOut, BezierVertexIn, RenderContext)

    class TestVertModule : public VertexModule<TestVertTraits>
    {
    public:
        VertexOut Vert(const Context& context,
            const VertexIn& vertexIn) const
        {
            VertexOut out;

            vec2 hash = vec2(std::sin((std::sin(vertexIn.PositionOS.x * 23820.0f) + context.Time * std::sin(vertexIn.PositionOS.z * 3457.90f))),
                std::sin((std::sin(vertexIn.PositionOS.y * 384.0f) + context.Time * std::sin(vertexIn.PositionOS.z * 934.0f))));

            out.PositionCS = context.Camera.Get2DProjectionMat()
                * vec4(vertexIn.PositionOS.x + hash.x, vertexIn.PositionOS.y + hash.y, 0.0f, 1.0f);

            out.RadiusCS = vertexIn.PositionOS.z * std::abs(context.Camera.Get2DProjectionMat()[1][1]);
            out.Color = vertexIn.Color;

            return out;
        }

        StructuredBuffer<VertexIn>* GetInputBuffer(const Context& context) const
        {
            return context.MeshBuffer;
        }

        StructuredBuffer<VertexOut>* GetOutputBuffer(const Context& context) const
        {
            return context.VertexBuffer;
        }
    };

    PIERRE_GEOM_TRAITS(TestGeomTraits, TestGeomModule, BezierGeomOut, BezierVertexOut, RenderContext)

    class TestGeomModule : public GeometryModule<GeometryType::Bezier, TestGeomTraits>
    {
    public:
        GeometryOut Geom(const Context& context,
            const GeomVertices& vertices) const
        {
            GeometryOut out{};

            out.AABB = GeometryFunctions::ComputeAABBFromCircles<GeometryType::Bezier>(
                {vec2(vertices[0].PositionCS.x, vertices[0].PositionCS.y),
                    vec2(vertices[1].PositionCS.x, vertices[1].PositionCS.y),
                    vec2(vertices[2].PositionCS.x, vertices[2].PositionCS.y),
                    vec2(vertices[3].PositionCS.x, vertices[3].PositionCS.y)},
                {vertices[0].RadiusCS, vertices[1].RadiusCS, vertices[2].RadiusCS, vertices[3].RadiusCS},
                context.DestDimensions);

            out.Vertices = vertices;

            return out;
        }

        StructuredBuffer<GeometryIn>* GetInputBuffer(const Context& context) const
        {
            return context.VertexBuffer;
        }

        StructuredBuffer<GeometryOut>* GetOutputBuffer(const Context& context) const
        {
            return context.GeometryBuffer;
        }
    };

    PIERRE_FRAG_TRAITS(TestFragTraits, TestFragModule, Color, BezierVertexOut, BezierGeomOut, RenderContext)

    class TestFragModule : public FragmentModule<GeometryType::Bezier, TestFragTraits>
    {
    public:
        FragmentOut Frag(const Context& context,
            const FragmentIn& fragmentIn) const
        {
            vec3 col = Math::LinearToSRGB(fragmentIn.In.Color);

            return Color::FromNormalizedFloatingPoint({col.r, col.g, col.b, 0.0f});
        }

        FrameBuffer<FragmentOut>* GetDestination(const Context& context) const
        {
            return context.ScreenBuffer;
        }

        StructuredBuffer<GeometryOut>* GetGeometryBuffer(const Context& context) const
        {
            return context.GeometryBuffer;
        }
    };
} // namespace Pierre
