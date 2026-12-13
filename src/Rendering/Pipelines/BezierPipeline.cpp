#include "BezierPipeline.hpp"

namespace Pierre
{
    BezierPipeline::BezierPipeline(const BezierPipelineConfig& config)
    {
        constexpr uint vertsPerCurve = std::to_underlying(GeometryType::Bezier);
        const uint vertexCount = config.numCurves * vertsPerCurve;

        vector<BezierVertexIn> vertices;
        vertices.reserve(vertexCount);

        for (uint c = 0; c < config.numCurves; c++)
        {
            const vec2 basePos = (vec2(Math::Hash13(c, config.seed)) - 0.5f) * 1.4f;

            for (uint v = 0; v < vertsPerCurve; v++)
            {
                const uint vertIndex = c * vertsPerCurve + v;
                const vec3 randVal = Math::Hash13(vertIndex, config.seed);

                const vec2 pos = basePos + (vec2(randVal) - 0.5f) * 0.6f;
                const float radius = glm::mix(0.006f, 0.045f, randVal.z);
                const vec3 color = Math::Hash13(vertIndex, config.seed + 942U);

                vertices.emplace_back(vec3(pos, radius), color);
            }
        }

        meshBuffer = std::make_unique<StructuredBuffer<BezierVertexIn>>(vertices.data(),
            vertices.size(),
            BezierVertexIn());

        vertexBuffer = std::make_unique<StructuredBuffer<BezierVertexOut>>(vertices.size(),
            BezierVertexOut());

        geometryBuffer = std::make_unique<StructuredBuffer<BezierGeomOut>>(config.numCurves,
            BezierGeomOut());
    }

    void BezierPipeline::Render(const TFrameParams& frame)
    {
        TContext context = GetContext(frame);

        RunStage(vertModule, context, frame.Dispatcher, JobPriority::MediumLow);
        RunStage(geomModule, context, frame.Dispatcher, JobPriority::Low);
        RunStage(fragModule, context, frame.Dispatcher, JobPriority::High);
    }
} // namespace Pierre
