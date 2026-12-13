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

    template<typename T>
    concept BezierVertex = InterpolatableVertex<T> && requires(T v) {
        requires std::same_as<decltype(v.RadiusCS), float>;
    };

    template<BezierVertex VertexOut>
    class BezierRasterizeHandle
    {
        constexpr static uint V_COUNT = std::to_underlying(GeometryType::Bezier);
        constexpr static uint NEWTON_RAPHSON_TILE_ITER = 5;
        constexpr static uint NEWTON_RAPHSON_PIXEL_ITER = 6;
        constexpr static float NEWTON_RAPHSON_STEP_EPS = 1e-3f;
        constexpr static uint MSAA_SEED_RES = 4;
        constexpr static float MAX_NEWTON_RAPHSON_STEP = 0.25f;

        static constexpr array<vec2, 8> MSAA_OFFSETS = {
            vec2(0.5625f, 0.3125f),
            vec2(0.4375f, 0.6875f),
            vec2(0.8125f, 0.5625f),
            vec2(0.3125f, 0.1875f),
            vec2(0.1875f, 0.8125f),
            vec2(0.0625f, 0.4375f),
            vec2(0.6875f, 0.9375f),
            vec2(0.9375f, 0.0625f)};

    public:
        using VertexArray = array<VertexOut, V_COUNT>;

    private:
        VertexArray vertices{};
        array<vec2, V_COUNT> screenPos{};
        array<vec2, V_COUNT> posCoeff{};
        array<float, V_COUNT> radCoeff{};
        float invc1Dot = 0.0f;
        bool isLinear = false;
        bool valid = false;
        float maxRadius{};
        mutable vec3 debug;

        struct TileSample
        {
            vec2 screenPos{};
            float bestT{};
        };

    public:
        BezierRasterizeHandle(const VertexArray& inVertices, const uvec2 screenRes, const bool inDoubleSided = true)
            : vertices(inVertices)
        {
            const vec2 halfRes = 0.5f * static_cast<vec2>(screenRes);
            array<float, V_COUNT> r{};

            for (uint i = 0; i < V_COUNT; i++)
            {
                const vec4& cs = vertices[i].PositionCS;

                screenPos[i] = vec2(
                    (cs.x + 1.0f) * halfRes.x,
                    (1.0f - cs.y) * halfRes.y);

                r[i] = std::max(vertices[i].RadiusCS * halfRes.y, 0.0f);
            }

            if (r[0] <= 0.0f && r[1] <= 0.0f && r[2] <= 0.0f && r[3] <= 0.0f) // invalid radii
                return;

            maxRadius = std::max({r[0], r[1], r[2], r[3]});

            CalculatePolyCoefficients(r);

            if (glm::dot(posCoeff[3], posCoeff[3]) < 1e-6f && glm::dot(posCoeff[2], posCoeff[2]) < 1e-6f)
            {
                const float c1Dot = glm::dot(posCoeff[1], posCoeff[1]);
                if (c1Dot < 1e-6f)
                    return;

                invc1Dot = 1.0f / c1Dot;
                isLinear = true;
            }

            valid = true;
        }

        void CalculatePolyCoefficients(const array<float, V_COUNT>& r)
        {
            radCoeff[0] = r[0];
            radCoeff[1] = 3.0f * (r[1] - r[0]);
            radCoeff[2] = 3.0f * (r[2] - 2.0f * r[1] + r[0]);
            radCoeff[3] = r[3] - 3.0f * r[2] + 3.0f * r[1] - r[0];

            const array<vec2, V_COUNT>& p = screenPos;

            posCoeff[0] = p[0];
            posCoeff[1] = 3.0f * (p[1] - p[0]);
            posCoeff[2] = 3.0f * (p[2] - 2.0f * p[1] + p[0]);
            posCoeff[3] = p[3] - 3.0f * p[2] + 3.0f * p[1] - p[0];
        }

        template<typename PixelFunc>
        void RasterizationLoop(const ScreenAABB tile,
            PixelFunc&& pixel) const
        {
            if (!valid)
                return;

            const vec2 tileMin = static_cast<vec2>(tile.Min);
            const vec2 tileMax = static_cast<vec2>(tile.Max);
            const vec2 tileCenter = 0.5f * (tileMin + tileMax);
            const float maxTileDist = glm::length(0.5f * (tileMax - tileMin)) + maxRadius + 1.0f;

            float dummyT = 0.0f;
            float centerDistSq = FLT_MAX;
            float dummyR = 0.0f;

            if (!FindClosestBranch(tileCenter, dummyT, centerDistSq, dummyR, maxTileDist * maxTileDist))
                return;

            for (int y = tile.Min.y; y < tile.Max.y; y++)
            {
                for (int x = tile.Min.x; x < tile.Max.x; x++)
                {
                    const vec2 pixelCenter = vec2(x, y) + 0.5f;
                    float t = 0.5f;
                    float curveDistSq = FLT_MAX;
                    float radius = 0.0f;

                    if (FindClosestBranch(pixelCenter, t, curveDistSq, radius, 0.0f))
                    {
                        pixel(static_cast<uint>(x), static_cast<uint>(y), InterpolateInput(t));
                    }
                }
            }
        }

    private:
        template<uint RES>
        static constexpr array<float, RES> INITIAL_SEEDS = []() consteval {
            array<float, RES> seeds{};
            constexpr float invSpan = 1.0f / static_cast<float>(RES - 1);
            for (uint i = 0; i < RES; i++)
            {
                seeds[i] = static_cast<float>(i) * invSpan;
            }
            return seeds;
        }();

        bool FindClosestBranch(const vec2 pixelCenter,
            float& outT,
            float& outDistSq,
            float& outRadius,
            const float maxAllowedDistSq) const
        {
            bool foundHit = false;
            float preferredT = -1.0f;

            for (const float seed : INITIAL_SEEDS<MSAA_SEED_RES>)
            {
                float candidateT = seed;
                float candidateDistSq = FLT_MAX;
                SolveNewtonRaphson<NEWTON_RAPHSON_PIXEL_ITER>(pixelCenter, seed, candidateT, candidateDistSq);

                const float r = EvalRadius(candidateT);
                const float limitSq = std::max(r * r, maxAllowedDistSq);
                if (candidateDistSq <= limitSq)
                {
                    if (!foundHit || candidateT > preferredT)
                    {
                        foundHit = true;
                        preferredT = candidateT;
                        outT = candidateT;
                        outDistSq = candidateDistSq;
                        outRadius = r;
                    }
                }
            }
            return foundHit;
        }

        VertexOut InterpolateInput(const float t) const
        {
            using Reflection = StructReflection<VertexOut>;

            const float s = 1.0f - t;
            const float s2 = s * s;
            const float t2 = t * t;
            const array<float, V_COUNT> weights = {
                s2 * s,
                3.0f * s2 * t,
                3.0f * s * t2,
                t2 * t};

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

                // if constexpr (requires { input.Color; } && std::same_as<FieldType, vec3>)
                // {
                //     if (static_cast<const void*>(&outField) == static_cast<const void*>(&input.Color))
                //     {
                //         // debug.x = (debug.x + 1) / static_cast<float>(NEWTON_RAPHSON_PIXEL_ITER + 1);
                //         outField = debug;
                //         return;
                //     }
                // }

                if constexpr (!std::integral<FieldType>)
                {
                    FieldType val{};
                    for (uint i = 0; i < V_COUNT; i++)
                    {
                        val += Reflection::GetMemberByIndex(vertices[i], index) * weights[i];
                    }
                    outField = val;
                } else
                {
                    outField = Reflection::GetMemberByIndex(vertices[0], index);
                }
            });

            return input;
        }

        template<uint RES>
        float CalculateSeedPos(const vec2 samplePos) const
        {
            if (isLinear)
            {
                const vec2 d = posCoeff[0] - samplePos;
                return std::clamp(-glm::dot(d, posCoeff[1]) * invc1Dot, 0.0f, 1.0f);
            }

            float bestT = 0.5f;
            float bestDistSq = FLT_MAX;

            for (const float seed : INITIAL_SEEDS<RES>)
            {
                float candidateT = seed;
                float candidateDistSq = FLT_MAX;
                SolveNewtonRaphson<NEWTON_RAPHSON_TILE_ITER>(samplePos, seed, candidateT, candidateDistSq);

                if (candidateDistSq < bestDistSq)
                {
                    bestDistSq = candidateDistSq;
                    bestT = candidateT;
                }
            }

            return bestT;
        }

        template<uint ITER>
        void SolveNewtonRaphson(const vec2 targetPos,
            const float startT,
            float& outT,
            float& outDistSq) const
        {
            if (isLinear)
            {
                SolveLinear(targetPos, outT, outDistSq);
                return;
            }

            float t = startT;
            for (uint i = 0; i < ITER; i++)
            {
                debug.r = static_cast<float>(i + 1) / static_cast<float>(ITER + 1);

                const vec2 bezierPos = EvalPoint(t);
                const vec2 firstDeriv = (3.0f * posCoeff[3] * t + 2.0f * posCoeff[2]) * t + posCoeff[1];
                const vec2 secondDeriv = 6.0f * posCoeff[3] * t + 2.0f * posCoeff[2];

                const vec2 diff = bezierPos - targetPos;
                const float grad = glm::dot(diff, firstDeriv);
                const float gaussNewton = glm::dot(firstDeriv, firstDeriv);
                const float hessian = gaussNewton + glm::dot(diff, secondDeriv);

                const float denom = (hessian > 1e-5f) ? hessian : std::max(gaussNewton, 1e-6f);
                const float step = glm::clamp(grad / denom, -MAX_NEWTON_RAPHSON_STEP, MAX_NEWTON_RAPHSON_STEP);

                t = std::clamp(t - step, 0.0f, 1.0f);
                if (std::abs(step) < NEWTON_RAPHSON_STEP_EPS)
                    break;
            }

            const vec2 finalDiff = EvalPoint(t) - targetPos;
            outT = t;
            outDistSq = glm::dot(finalDiff, finalDiff);
        }

        inline void SolveLinear(const vec2 targetPos,
            float& outT,
            float& outDistSq) const
        {
            const vec2 distVec = posCoeff[0] - targetPos;
            const float t = -glm::dot(distVec, posCoeff[1]) * invc1Dot;
            const float tClamped = std::clamp(t, 0.0f, 1.0f);
            const vec2 diff = posCoeff[1] * tClamped + distVec;
            outT = tClamped;
            outDistSq = glm::dot(diff, diff);
        }

        inline vec2 EvalPoint(const float t) const
        {
            return ((posCoeff[3] * t + posCoeff[2]) * t + posCoeff[1]) * t + posCoeff[0];
        }

        inline float EvalRadius(const float t) const
        {
            return ((radCoeff[3] * t + radCoeff[2]) * t + radCoeff[1]) * t + radCoeff[0];
        }
    };

    template<InterpolatableVertex VertexOut>
    class BezierRasterizeHandleDeprecated
    {
        constexpr static uint V_COUNT = std::to_underlying(GeometryType::Bezier);
        constexpr static uint NEWTON_RAPHSON_TILE_ITER = 10;
        constexpr static uint NEWTON_RAPHSON_PIXEL_ITER = 6;
        constexpr static float NEWTON_RAPHSON_ERROR_EPS = 1e-2f;
        constexpr static float NEWTON_RAPHSON_STEP_EPS = 1e-3f;

    public:
        using VertexArray = array<VertexOut, V_COUNT>;

    private:
        VertexArray vertices{};
        array<array<float, 4>, 4> bernsteinCoeff{};
        vec2 halfRes{};
        bool doubleSided = true;
        bool valid = false;
        mutable vec3 debug{};

    public:
        BezierRasterizeHandleDeprecated(const VertexArray& inVertices,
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

        struct TileSample
        {
            vec2 screenPos{};
            vec2 uv = vec2(0.5f, 0.5f);
        };

        template<typename PixelFunc>
        void RasterizationLoop(const ScreenAABB tile,
            PixelFunc&& pixel) const
        {
            if (!valid || tile.Max.x <= tile.Min.x || tile.Max.y <= tile.Min.y)
                return;

            static constexpr array<vec2, 8> MSAA_OFFSETS = {
                vec2(0.5625f, 0.3125f),
                vec2(0.4375f, 0.6875f),
                vec2(0.8125f, 0.5625f),
                vec2(0.3125f, 0.1875f),
                vec2(0.1875f, 0.8125f),
                vec2(0.0625f, 0.4375f),
                vec2(0.6875f, 0.9375f),
                vec2(0.9375f, 0.0625f)};

            const vec2 tileMin = static_cast<vec2>(tile.Min);
            const vec2 tileSize = static_cast<vec2>(tile.Max - tile.Min);

            array<TileSample, 8> samples{};
            uint sampleCount = 0;

            for (uint i = 0; i < 8; i++)
            {
                const vec2 samplePos = tileMin + MSAA_OFFSETS[i] * tileSize;
                vec2 sampleUV(0.5f);
                if (SolveNewtonRaphson<NEWTON_RAPHSON_TILE_ITER, false>(samplePos, vec2(0.5f), sampleUV))
                {
                    samples[sampleCount++] = {samplePos, glm::clamp(sampleUV, vec2(0.0f), vec2(1.0f))};
                }
            }

            for (int y = tile.Min.y; y < tile.Max.y; y++)
            {
                for (int x = tile.Min.x; x < tile.Max.x; x++)
                {
                    const vec2 pixelCenter = vec2(x, y) + 0.5f;
                    vec2 startUV(0.5f);

                    if (sampleCount > 0)
                    {
                        float bestDistSq = FLT_MAX;
                        for (uint i = 0; i < sampleCount; i++)
                        {
                            const vec2 d = samples[i].screenPos - pixelCenter;
                            const float distSq = glm::dot(d, d);
                            if (distSq < bestDistSq)
                            {
                                bestDistSq = distSq;
                                startUV = samples[i].uv;
                            }
                        }
                    }

                    vec2 uv{};
                    if (InsideSurface(x, y, startUV, uv))
                    {
                        pixel(static_cast<uint>(x), static_cast<uint>(y), InterpolateInput(uv));
                    }
                }
            }
        }

    private:
        bool InsideSurface(const int x,
            const int y,
            const vec2 startUV,
            vec2& outUV) const
        {
            return SolveNewtonRaphson<NEWTON_RAPHSON_PIXEL_ITER, true>(vec2(x, y) + 0.5f,
                startUV,
                outUV);
        }

        template<uint ITER, bool DISCARD>
        bool SolveNewtonRaphson(const vec2 pixelCenter,
            const vec2 startUV,
            vec2& outUV) const
        {
            vec2 uv = startUV;
            vec2 step = vec2(0.0f);
            float prevErrorSquared = FLT_MAX;
            float finalDeterminant = 0.0f;

            for (uint i = 0; i < ITER; i++)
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

                if (errorSquared > prevErrorSquared)
                {
                    step *= 0.5f;
                    uv += step;
                    continue;
                }

                prevErrorSquared = errorSquared;

                const float determinant = glm::determinant(jacobian);
                finalDeterminant = determinant;

                if (std::abs(determinant) < 1e-6f)
                    return false;

                const float invDeterminant = 1.0f / determinant;
                const mat2x2 invJacob = mat2x2(
                    +jacobian[1][1] * invDeterminant,
                    -jacobian[0][1] * invDeterminant,
                    -jacobian[1][0] * invDeterminant,
                    +jacobian[0][0] * invDeterminant);

                step = glm::clamp(invJacob * currentError, vec2(-0.35f), vec2(0.35f));
                uv -= step;

                if (std::abs(step.x) < NEWTON_RAPHSON_STEP_EPS
                    && std::abs(step.y) < NEWTON_RAPHSON_STEP_EPS)
                {
                    break;
                }
            }

            if constexpr (DISCARD)
            {
                if (!(uv.x >= -1e-4f && uv.x <= 1.0001f
                        && uv.y >= -1e-4f && uv.y <= 1.0001f))
                {
                    return false;
                }

                vec2 finalPixelPos{};
                mat2x2 finalJacobian{};
                if (!EvaluateBezierSurface(uv, finalPixelPos, finalJacobian))
                {
                    return false;
                }

                const vec2 finalError = finalPixelPos - pixelCenter;
                if (!(glm::dot(finalError, finalError) <= 0.5f))
                {
                    return false;
                }

                if (finalDeterminant > 0.0f && !doubleSided)
                {
                    return false;
                }

                outUV = glm::clamp(uv, vec2(0.0f), vec2(1.0f));
            }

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

                // if constexpr (requires { input.Color; } && std::same_as<FieldType, vec3>)
                // {
                //     if (static_cast<const void*>(&outField) == static_cast<const void*>(&input.Color))
                //     {
                //         // debug.x = (debug.x + 1) / static_cast<float>(NEWTON_RAPHSON_PIXEL_ITER + 1);
                //         outField = debug;
                //         return;
                //     }
                // }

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
