#pragma once

#include "../Core.hpp"
#include "../Geometry/Modules/BezierModules.hpp"
#include "../GeometryPipeline.hpp"
#include "../Geometry/Modules/Math.hpp"

namespace Pierre
{
    struct BezierPipelineConfig
    {
        uint numCurves = 3;
        uint seed = 0;
    };

    class BezierPipeline final : public GeometryPipeline<RenderContext, DispatcherSize::S512>
    {
    private:
        unique_ptr<StructuredBuffer<BezierVertexIn>> meshBuffer = nullptr;
        unique_ptr<StructuredBuffer<BezierVertexOut>> vertexBuffer = nullptr;
        unique_ptr<StructuredBuffer<BezierGeomOut>> geometryBuffer = nullptr;
        TestVertModule vertModule{};
        TestGeomModule geomModule{};
        TestFragModule fragModule{};

    public:
        BezierPipeline(const BezierPipelineConfig& config);
        virtual void Render(const TFrameParams& frame) override;

    protected:
        virtual TContext GetContext(const TFrameParams& frame) override
        {
            TContext context = CreateBaseContext(frame);
            context.DestDimensions = uvec2(frame.ScreenBuffer->GetWidth(), frame.ScreenBuffer->GetHeight());
            context.NumVertices = meshBuffer->GetElementCount();
            context.VertexGroupSize = std::to_underlying(GeometryType::Bezier);
            context.DestTileSize = frame.ScreenBuffer->GetTileSize();
            context.MeshBuffer = meshBuffer.get();
            context.VertexBuffer = vertexBuffer.get();
            context.GeometryBuffer = geometryBuffer.get();

            return context;
        }
    };
} // namespace Pierre
