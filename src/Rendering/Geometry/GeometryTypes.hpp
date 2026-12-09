#pragma once

#include "Core.hpp"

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

    class TriangleRasterizeHandle
    {
    private:
        array<vec2, 3> screenPos{};
        array<float, 3> invW{};
        array<float, 3> ndcDepth{};
        vec3 stepX{};
        vec3 stepY{};
        vec3 bias{};
        float invAreaSquared = 0.0f;
        bool valid = false;

    public:
        TriangleRasterizeHandle(const array<vec4, 3>& clipSpacePos,
            const uvec2 screenRes,
            const bool doubleSided = true);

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
                        pixel(static_cast<uint>(x), static_cast<uint>(y));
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
    };
} // namespace Pierre
