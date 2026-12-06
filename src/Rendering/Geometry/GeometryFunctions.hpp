#pragma once

#include "Core.hpp"
#include "RenderModules.hpp"

namespace Pierre
{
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

    class GeometryFunctions
    {
    public:
        template<GeometryType T>
        static ScreenAABB ComputeAABB(const array<vec4, std::to_underlying(T)> positions,
            const uvec2 screenRes)
        {
            array<uint, NUM_FRUSTUM_PLANES> outsideCounts{};
            vec2 min = vec2(FLT_MAX);
            vec2 max = vec2(-FLT_MAX);
            vec2 resHalf = 0.5f * static_cast<vec2>(screenRes);

            for (const auto& pos : positions)
            {
                if (!VertexOutsideCount(pos,
                        outsideCounts,
                        min,
                        max,
                        resHalf))
                {
                    return {};
                }
            }

            if (AnyVerticesOutsideFrustum<T>(outsideCounts))
            {
                return {};
            }

            ScreenAABB bounds{};
            bounds.Min.x = std::max(0, static_cast<int>(std::floor(min.x)));
            bounds.Min.y = std::max(0, static_cast<int>(std::floor(min.y)));
            bounds.Max.x = std::min((int)screenRes.x - 1, static_cast<int>(std::ceil(max.x)));
            bounds.Max.y = std::min((int)screenRes.y - 1, static_cast<int>(std::ceil(max.y)));

            return bounds;
        }

    private:
        static bool VertexOutsideCount(const vec4& pos,
            array<uint, NUM_FRUSTUM_PLANES>& outsideCounts,
            vec2& min,
            vec2& max,
            const vec2& resHalf);

        template<GeometryType T>
        static bool AnyVerticesOutsideFrustum(const array<uint, NUM_FRUSTUM_PLANES>& outsideCounts)
        {
            return std::ranges::any_of(outsideCounts, [](uint count) { return count == std::to_underlying(T); });
        }
    };
} // namespace Pierre
