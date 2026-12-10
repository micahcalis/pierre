#pragma once

#include "Core.hpp"
#include "GeometryTypes.hpp"
#include "StructReflection.hpp"
#include "Modules/Math.hpp"

namespace Pierre
{
    template<typename T>
    concept InterpolatableVertex = std::is_aggregate_v<T>
        && std::default_initializable<T>
        && requires(T v) {
               v.PositionCS;
               requires std::same_as<decltype(v.PositionCS), vec4>;
           };

    template<InterpolatableVertex VertexOut>
    class TriangleRasterizeHandle
    {
    public:
        using VertexArray = array<VertexOut, 3>;

    private:
        VertexArray vertices{};
        array<vec2, 3> screenPos{};
        array<float, 3> invW{};
        array<float, 3> ndcDepth{};
        vec3 stepX{};
        vec3 stepY{};
        vec3 bias{};
        float invAreaSquared = 0.0f;
        bool valid = false;

    public:
        TriangleRasterizeHandle(const VertexArray& inVertices,
            const uvec2 screenRes,
            const bool doubleSided = true)
            : vertices(inVertices)
        {
            const vec2 halfRes = 0.5f * static_cast<vec2>(screenRes);

            for (uint i = 0; i < 3; i++)
            {
                invW[i] = 1.0f / vertices[i].PositionCS.w;
                ndcDepth[i] = vertices[i].PositionCS.z * invW[i];

                screenPos[i] = vec2((vertices[i].PositionCS.x * invW[i] + 1.0f) * halfRes.x,
                    (1.0f - vertices[i].PositionCS.y * invW[i]) * halfRes.y);
            }

            float areaSquared = Math::EdgeFunction(screenPos[0], screenPos[1], screenPos[2]);

            if (std::abs(areaSquared) < 1e-6f)
                return; // triangle too small to rasterize = invalid

            if (areaSquared < 0.0f) // looking at triangle backside
            {
                if (!doubleSided)
                    return;

                std::swap(vertices[1], vertices[2]);
                std::swap(screenPos[1], screenPos[2]);
                std::swap(invW[1], invW[2]);
                std::swap(ndcDepth[1], ndcDepth[2]);
                areaSquared = -areaSquared;
            }

            invAreaSquared = 1.0f / areaSquared;

            stepX = vec3(screenPos[2].y - screenPos[1].y,
                screenPos[0].y - screenPos[2].y,
                screenPos[1].y - screenPos[0].y);

            stepY = vec3(screenPos[1].x - screenPos[2].x,
                screenPos[2].x - screenPos[0].x,
                screenPos[0].x - screenPos[1].x);

            bias = vec3(IsTopLeftEdge(screenPos[1], screenPos[2]) ? 0.0f : -1e-6f,
                IsTopLeftEdge(screenPos[2], screenPos[0]) ? 0.0f : -1e-6f,
                IsTopLeftEdge(screenPos[0], screenPos[1]) ? 0.0f : -1e-6f);

            valid = true;
        }

        template<typename PixelFunc>
        void RasterizationLoop(const ScreenAABB tile,
            PixelFunc&& pixel) const
        {
            if (!valid)
                return;

            const vec2 startPos = static_cast<vec2>(tile.Min) + 0.5f;

            vec3 wRow = vec3(Math::EdgeFunction(screenPos[1], screenPos[2], startPos),
                            Math::EdgeFunction(screenPos[2], screenPos[0], startPos),
                            Math::EdgeFunction(screenPos[0], screenPos[1], startPos))
                + bias;

            for (int y = tile.Min.y; y < tile.Max.y; y++)
            {
                vec3 w = wRow;
                for (int x = tile.Min.x; x < tile.Max.x; x++)
                {
                    if (InsideTriangle(w))
                    {
                        BarycentricWeights weights(GetBarycentricCoord(w), invW);
                        pixel(static_cast<uint>(x), static_cast<uint>(y), InterpolateInput(weights));
                    }

                    w += stepX;
                }
                wRow += stepY;
            }
        }

    private:
        static inline bool IsTopLeftEdge(const vec2& a, const vec2& b)
        {
            return (a.y == b.y && b.x < a.x) || (b.y > a.y);
        }

        static inline bool InsideTriangle(vec3 w)
        {
            return w.x >= 0.0f
                && w.y >= 0.0f
                && w.z >= 0.0f;
        }

        inline vec3 GetBarycentricCoord(const vec3 w) const
        {
            return glm::max(w - bias, vec3(0.0f)) * invAreaSquared;
        }

        VertexOut InterpolateInput(const BarycentricWeights& baryc) const
        {
            using Reflection = StructReflection<VertexOut>;

            VertexOut input{};
            input.PositionCS = vertices[0].PositionCS;

            Reflection::ForEachIndex([&](auto index) {
                auto& outField = Reflection::GetMemberByIndex(input, index);

                if (static_cast<const void*>(&outField) == static_cast<const void*>(&input.PositionCS))
                    return;

                const auto& f0 = Reflection::GetMemberByIndex(vertices[0], index);
                const auto& f1 = Reflection::GetMemberByIndex(vertices[1], index);
                const auto& f2 = Reflection::GetMemberByIndex(vertices[2], index);

                using FieldType = std::remove_cvref_t<decltype(outField)>;
                if constexpr (!std::integral<FieldType>)
                {
                    outField = (f0 * baryc.Weights[0]
                                   + f1 * baryc.Weights[1]
                                   + f2 * baryc.Weights[2])
                        * baryc.PerspectiveWeight;
                } else
                {
                    outField = f0;
                }
            });

            return input;
        }
    };

    template<InterpolatableVertex VertexOut>
    class BezierRasterizeHandle
    {
        constexpr static uint V_COUNT = std::to_underlying(GeometryType::Bezier);
        constexpr static uint NEWTON_RAPHSON_ITER = 6;
        constexpr static float NEWTON_RAPHSON_ERROR_EPS = 1e-3f;
        constexpr static float NEWTON_RAPHSON_STEP_EPS = 1e-4f;

    public:
        using VertexArray = array<VertexOut, V_COUNT>;

    private:
        VertexArray vertices{};
        vec2 halfRes{};
        bool doubleSided = true;
        bool valid = false;

    public:
        BezierRasterizeHandle(const VertexArray& inVertices,
            const uvec2 screenRes,
            const bool inDoubleSided = true)
            : vertices(inVertices)
            , halfRes(0.5f * static_cast<vec2>(screenRes))
            , doubleSided(inDoubleSided)
        {
            for (uint i = 0; i < V_COUNT; i++)
            {
                if (vertices[i].PositionCS.w <= 1e-6f) // if vertex behind near plane
                    return;
            }

            valid = true;
        }

        template<typename PixelFunc>
        void RasterizationLoop(const ScreenAABB tile,
            PixelFunc&& pixel) const
        {
            if (!valid)
                return;

            for (int y = tile.Min.y; y < tile.Max.y; y++)
            {
                for (int x = tile.Min.x; x < tile.Max.x; x++)
                {
                    vec2 uv{};
                    if (InsideSurface(x, y, uv))
                    {
                        pixel(static_cast<uint>(x), static_cast<uint>(y), InterpolateInput(uv));
                    }
                }
            }
        }

    private:
        bool InsideSurface(const int x, const int y, vec2& outUV) const
        {
            return SolveNewtonRaphson(vec2(x, y) + 0.5f, outUV);
        }

        bool SolveNewtonRaphson(const vec2 pixelCenter, vec2& outUV) const
        {
            vec2 uv = vec2(0.5f);
            vec2 step = vec2(0.0f);
            float prevErrorSquared = FLT_MAX;
            float finalDeterminant = 0;

            for (uint i = 0; i < NEWTON_RAPHSON_ITER; i++)
            {
                vec2 pixelPos{};
                mat2x2 jacobian{};

                if (!EvaluateBezierSurface(uv, pixelPos, jacobian))
                {
                    return false;
                }

                const vec2 currentError = pixelPos - pixelCenter;

                if (std::abs(currentError.x) < NEWTON_RAPHSON_ERROR_EPS
                    && std::abs(currentError.y) < NEWTON_RAPHSON_ERROR_EPS)
                {
                    break;
                }

                const float errorSquared = glm::dot(currentError, currentError);

                if (errorSquared > prevErrorSquared) // if iteration resulted in greater error, step back by half
                {
                    step *= 0.5f;
                    uv += step;
                    continue;
                }
                prevErrorSquared = errorSquared;

                const float determinant = glm::determinant(jacobian);
                finalDeterminant = determinant;

                if (std::abs(determinant) < 1e-6f) // if viewed edge-on (meaning invisible)
                    return false;

                const float invDeterminant = 1.0f / determinant;
                const mat2x2 invJacob = mat2x2(
                    +jacobian[1][1] * invDeterminant,
                    -jacobian[0][1] * invDeterminant,
                    -jacobian[1][0] * invDeterminant,
                    +jacobian[0][0] * invDeterminant);

                step = invJacob * currentError;
                uv -= step;

                if (std::abs(step.x) < NEWTON_RAPHSON_STEP_EPS
                    && std::abs(step.y) < NEWTON_RAPHSON_STEP_EPS) // if approximation is close enough
                {
                    break;
                }
            }

            if (uv.x < 0.0f || uv.x > 1.0f
                || uv.y < 0.0f || uv.y > 1.0f) // if uv is outside of surface
            {
                return false;
            }

            if (finalDeterminant > 0.0f && !doubleSided) // looking at back of surface
            {
                return false;
            }

            outUV = uv;
            return true;
        }

        struct BezierPair
        {
            array<float, 4> blend{};
            array<float, 4> derivative{};
        };

        VertexOut InterpolateInput(const vec2 uv) const
        {
            using Reflection = StructReflection<VertexOut>;
            static constexpr uint CUBIC_C = 4;

            BezierPair bezierU{}, bezierV{};
            EvalCubicBernstein(uv.x, bezierU);
            EvalCubicBernstein(uv.y, bezierV);

            array<float, V_COUNT> weights{};
            for (uint j = 0; j < CUBIC_C; j++)
            {
                for (uint i = 0; i < CUBIC_C; i++)
                {
                    weights[j * CUBIC_C + i] = bezierU.blend[i] * bezierV.blend[j];
                }
            }

            VertexOut input{};
            for (uint i = 0; i < V_COUNT; i++)
            {
                input.PositionCS += vertices[i].PositionCS * weights[i];
            }

            Reflection::ForEachIndex([&](auto index) {
                auto& outField = Reflection::GetMemberByIndex(input, index);

                if (static_cast<const void*>(&outField) == static_cast<const void*>(&input.PositionCS))
                    return;

                using FieldType = std::remove_cvref_t<decltype(outField)>;
                if constexpr (!std::integral<FieldType>)
                {
                    FieldType sum{};
                    for (uint i = 0; i < V_COUNT; i++)
                    {
                        sum += Reflection::GetMemberByIndex(vertices[i], index) * weights[i];
                    }
                    outField = sum;
                } else
                {
                    outField = Reflection::GetMemberByIndex(vertices[0], index);
                }
            });

            return input;
        }

        bool EvaluateBezierSurface(const vec2 uv,
            vec2& outPixelPos,
            mat2x2& outJacobian) const
        {
            static constexpr uint CUBIC_C = 4;

            BezierPair bezierU{}, bezierV{};
            EvalCubicBernstein(uv.x, bezierU);
            EvalCubicBernstein(uv.y, bezierV);

            vec4 clipSpacePos{};
            vec4 clipspaceDerivU{};
            vec4 clipspaceDerivV{};

            for (uint j = 0; j < CUBIC_C; j++)
            {
                for (uint i = 0; i < CUBIC_C; i++)
                {
                    const vec4& controlPos = vertices[j * CUBIC_C + i].PositionCS;

                    clipSpacePos += controlPos * (bezierU.blend[i] * bezierV.blend[j]);
                    clipspaceDerivU += controlPos * (bezierV.blend[j] * bezierU.derivative[i]);
                    clipspaceDerivV += controlPos * (bezierU.blend[i] * bezierV.derivative[j]);
                }
            }

            if (clipSpacePos.w <= 1e-6f) // if point is behind near plane
                return false;

            const float invW = 1.0f / clipSpacePos.w;
            const vec2 ndc = vec2(clipSpacePos.x, clipSpacePos.y) * invW;

            outPixelPos.x = (ndc.x + 1.0f) * halfRes.x;
            outPixelPos.y = (1.0f - ndc.y) * halfRes.y;

            outJacobian[0][0] = (clipspaceDerivU.x - ndc.x * clipspaceDerivU.w) * invW * halfRes.x;
            outJacobian[0][1] = -(clipspaceDerivU.y - ndc.y * clipspaceDerivU.w) * invW * halfRes.y;

            outJacobian[1][0] = (clipspaceDerivV.x - ndc.x * clipspaceDerivV.w) * invW * halfRes.x;
            outJacobian[1][1] = -(clipspaceDerivV.y - ndc.y * clipspaceDerivV.w) * invW * halfRes.y;

            return true;
        }

        static inline void EvalCubicBernstein(const float t, BezierPair& out)
        {
            const float s = 1.0f - t;
            const float s2 = s * s;
            const float t2 = t * t;

            out.blend[0] = s2 * s;
            out.blend[1] = 3.0f * s2 * t;
            out.blend[2] = 3.0f * s * t2;
            out.blend[3] = t2 * t;

            out.derivative[0] = -3.0f * s2;
            out.derivative[1] = 3.0f * s * (s - 2.0f * t);
            out.derivative[2] = 3.0f * t * (2.0f * s - t);
            out.derivative[3] = 3.0f * t2;
        }
    };

    template<GeometryType GeomType, typename VertexOut>
    class Rasterizer
    {
    private:
        static consteval auto SelectHandle()
        {
            if constexpr (GeomType == GeometryType::Triangle)
                return std::type_identity<TriangleRasterizeHandle<VertexOut>>{};
            else if constexpr (GeomType == GeometryType::Bezier)
                return std::type_identity<BezierRasterizeHandle<VertexOut>>{};
            else
                static_assert(false, "Unsupported GeometryType");
        }

    public:
        using RasterizeHandle = typename decltype(SelectHandle())::type;
        using VertexArray = array<VertexOut, std::to_underlying(GeomType)>;

    private:
        RasterizeHandle handle;

    public:
        Rasterizer(const VertexArray& inVertices,
            const uvec2 screenRes,
            const bool doubleSided = true)
            : handle(inVertices, screenRes, doubleSided)
        {
        }

        template<typename PixelFunc>
        void Execute(const ScreenAABB tile,
            PixelFunc&& pixel) const
        {
            handle.RasterizationLoop(tile, std::forward<PixelFunc>(pixel));
        }
    };
} // namespace Pierre
