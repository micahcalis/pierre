#pragma once

#include "../RenderModules.hpp"
#include "Math.hpp"

namespace Pierre
{
    struct TestVertexIn
    {
        vec3 PositionOS{};
        vec3 Color{};
    };

    struct TestVertexOut
    {
        vec4 PositionCS{};
        vec3 Color{};
    };

    struct TestGeomOut
    {
        ScreenAABB AABB{};
        array<TestVertexOut, std::to_underlying(GeometryType::Bezier)> Vertices{};
    };

    struct RenderContext : public FragmentContext
        , public VertexContext
    {
        ColorBuffer* ScreenBuffer = nullptr;
        StructuredBuffer<TestVertexIn>* MeshBuffer = nullptr;
        StructuredBuffer<TestVertexOut>* VertexBuffer = nullptr;
        StructuredBuffer<TestGeomOut>* GeometryBuffer = nullptr;
        float Time{};
    };

    PIERRE_VERT_TRAITS(TestVertTraits, TestVertModule, TestVertexOut, TestVertexIn, RenderContext)

    class TestVertModule : public VertexModule<TestVertTraits>
    {
        VertexOut Vert(const Context& context,
            const VertexIn& vertexIn) const
        {
            VertexOut out;
            out.PositionCS = vec4(vertexIn.PositionOS, 1.0f);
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

    PIERRE_GEOM_TRAITS(TestGeomTraits, TestGeomModule, TestGeomOut, TestVertexOut, RenderContext)

    class TestGeomModule : public GeometryModule<GeometryType::Bezier, TestGeomTraits>
    {
    public:
        GeometryOut Geom(const Context& context,
            const GeomVertices& vertices) const
        {
            array<vec4, std::to_underlying(GeometryType::Bezier)> positions;
            for (uint i = 0; i < positions.size(); i++)
            {
                positions[i] = vertices[i].PositionCS;
            }

            GeometryOut out;
            out.AABB = GeometryFunctions::ComputeAABB<GeometryType::Bezier>(std::move(positions),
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

    PIERRE_FRAG_TRAITS(TestFragTraits, TestFragModule, Color, TestVertexOut, TestGeomOut, RenderContext)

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
