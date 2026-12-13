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
            float hash = std::sin((std::sin(vertexIn.PositionOS.x * 23820.0f) + context.Time) * std::cos(vertexIn.PositionOS.z * 494.0f));
            vec3 animatedPos = vec3(vertexIn.PositionOS.x, vertexIn.PositionOS.y + hash, vertexIn.PositionOS.z);

            out.PositionCS = context.Camera.GetViewProjMat() * vec4(animatedPos, 1.0f);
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
