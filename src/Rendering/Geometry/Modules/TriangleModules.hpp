#pragma once

#include "../RenderModules.hpp"
#include "Math.hpp"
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
        vec3 Color{};
    };

    struct BezierGeomOut
    {
        ScreenAABB AABB{};
        array<BezierVertexOut, std::to_underlying(GeometryType::Triangle)> Vertices{};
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

    static constexpr vec2 center = (vec2(0.0f, 0.5f) + vec2(0.5f, -0.5f) + vec2(-0.5f, -0.5f)) * (1.0f / 3.0f);

    class TestVertModule : public VertexModule<TestVertTraits>
    {
    public:
        VertexOut Vert(const Context& context,
            const VertexIn& vertexIn) const
        {
            VertexOut out;

            out.PositionCS = context.Camera.GetViewProjMat() * vec4(vertexIn.PositionOS, 1.0f);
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

    class TestGeomModule : public GeometryModule<GeometryType::Triangle, TestGeomTraits>
    {
    public:
        GeometryOut Geom(const Context& context,
            const GeomVertices& vertices) const
        {
            GeometryOut out{};

            out.AABB = GeometryFunctions::ComputeAABB<GeometryType::Triangle>(
                {vertices[0].PositionCS,
                    vertices[1].PositionCS,
                    vertices[2].PositionCS},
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

    class TestFragModule : public FragmentModule<GeometryType::Triangle, TestFragTraits>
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
