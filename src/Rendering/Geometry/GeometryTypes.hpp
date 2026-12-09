#pragma once

#include "Core.hpp"
#include "StructReflection.hpp"

namespace Pierre
{
    enum class GeometryType : uint
    {
        Triangle = 3,
        Bezier = 4
    };

    struct ScreenAABB
    {
        // invalid by default
        ivec2 Min{1, 1};
        ivec2 Max{0, 0};

        constexpr bool IsValid() const
        {
            return Min.x <= Max.x && Min.y <= Max.y;
        }

        static constexpr bool Intersect(ScreenAABB a, ScreenAABB b)
        {
            return a.Min.x <= b.Max.x
                && a.Max.x >= b.Min.x
                && a.Min.y <= b.Max.y
                && a.Max.y >= b.Min.y;
        }
    };

    struct BarycentricWeights
    {
        array<float, 3> Weights{};
        float PerspectiveWeight{};

        BarycentricWeights(const vec3 barycentricCoord,
            const array<float, 3>& invW)
        {
            Weights[0] = barycentricCoord.x * invW[0];
            Weights[1] = barycentricCoord.y * invW[1];
            Weights[2] = barycentricCoord.z * invW[2];

            PerspectiveWeight = 1.0f / (Weights[0] + Weights[1] + Weights[2]);
        }
    };

    enum class FrustumPlane : uint
    {
        Left = 0,
        Right = 1,
        Bottom = 2,
        Top = 3,
        Near = 4,
        Far = 5
    };

    static const uint NUM_FRUSTUM_PLANES = 6;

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
        using VertexType = VertexOut;
        using VertexArray = array<VertexType, 3>;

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

            float areaSquared = EdgeFunction(screenPos[0], screenPos[1], screenPos[2]);

            if (std::abs(areaSquared) < 1e-6f)
                return; // triangle to small to rasterize = invalid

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
            PixelFunc&& pixel)
        {
            if (!valid)
                return;

            const vec2 startPos = static_cast<vec2>(tile.Min) + 0.5f;

            vec3 wRow = vec3(EdgeFunction(screenPos[1], screenPos[2], startPos),
                            EdgeFunction(screenPos[2], screenPos[0], startPos),
                            EdgeFunction(screenPos[0], screenPos[1], startPos))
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
        static inline float EdgeFunction(const vec2& a, const vec2& b, const vec2& p)
        {
            return (p.x - a.x) * (b.y - a.y) - (p.y - a.y) * (b.x - a.x);
        }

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

        inline vec3 GetBarycentricCoord(const vec3 w)
        {
            return glm::max(w - bias, vec3(0.0f)) * invAreaSquared;
        }

        VertexOut InterpolateInput(const BarycentricWeights& baryc) const
        {
            VertexOut input{};
            input.PositionCS = vertices[0].PositionCS;

            StructReflection<VertexOut>::ForEachIndex([&](auto index) {
                constexpr size_t I = index.value;

                auto& outField = boost::pfr::get<I>(input);
                if (static_cast<const void*>(&outField) == static_cast<const void*>(&input.PositionCS))
                    return;

                const auto& f0 = boost::pfr::get<I>(vertices[0]);
                const auto& f1 = boost::pfr::get<I>(vertices[1]);
                const auto& f2 = boost::pfr::get<I>(vertices[2]);

                using FieldType = std::remove_cvref_t<decltype(outField)>;
                if constexpr (std::integral<FieldType>)
                {
                    outField = f0;
                } else
                {
                    outField = (f0 * baryc.Weights[0]
                                   + f1 * baryc.Weights[1]
                                   + f2 * baryc.Weights[2])
                        * baryc.PerspectiveWeight;
                }
            });

            return input;
        }
    };
} // namespace Pierre
