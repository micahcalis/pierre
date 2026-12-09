#pragma once

#include "Core.hpp"
#include "FrameBuffer.hpp"
#include "MultiThreading/ThreadPool.hpp"
#include "MultiThreading/Dispatch.hpp"
#include "Geometry/RenderModules.hpp"
#include "Geometry/GeometryFunctions.hpp"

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
        array<TestVertexOut, std::to_underlying(GeometryType::Triangle)> Vertices{};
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
    public:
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

    PIERRE_GEOM_TRAITS(TestGeomTraits, TestGeomModule, TestGeomOut, TestVertexOut, RenderContext);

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

    inline float LinearToSRGB(float c)
    {
        c = glm::clamp(c, 0.0f, 1.0f);
        return (c <= 0.0031308f)
            ? (12.92f * c)
            : (1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f);
    }

    inline vec3 LinearToSRGB(const vec3& linearColor)
    {
        return vec3(
            LinearToSRGB(linearColor.r),
            LinearToSRGB(linearColor.g),
            LinearToSRGB(linearColor.b));
    }

    PIERRE_FRAG_TRAITS(TestFragTraits, TestFragModule, Color, TestVertexOut, TestGeomOut, RenderContext)

    class TestFragModule : public FragmentModule<GeometryType::Triangle, TestFragTraits>
    {
    public:
        FragmentOut Frag(const Context& context,
            const FragmentIn& fragmentIn) const
        {
            // float u = static_cast<float>(vertexOut.PixelPos.x) / static_cast<float>(context.DestDimensions.x);
            // float v = 1.0f - static_cast<float>(vertexOut.PixelPos.y) / static_cast<float>(context.DestDimensions.y);
            // float b = std::sin(context.Time) * 0.5f + 0.5f;

            // return Color::FromNormalizedFloatingPoint({u, v, b, 0});
            //
            //
            vec3 col = LinearToSRGB(fragmentIn.In.Color);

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

    class RenderPipeline
    {
    private:
        unique_ptr<Dispatcher<DispatcherSize::S512>> dispatcher = nullptr;

    public:
        RenderPipeline(ThreadPool* threadPool);
        void Execute(RenderContext& context);
    };
} // namespace Pierre
