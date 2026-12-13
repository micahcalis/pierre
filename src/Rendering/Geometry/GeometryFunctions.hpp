#pragma once

#include "Core.hpp"
#include "GeometryTypes.hpp"

namespace Pierre
{
    class GeometryFunctions
    {
    public:
        template<GeometryType T>
        static uint GetGeometryCount(const uint numVertices)
        {
            return numVertices / std::to_underlying(T);
        }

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

            if (AnyOutsideFrustum<T>(outsideCounts))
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

        inline static ScreenAABB CircleToAABB(const vec2 clipPos,
            const float clipRadius,
            const vec2 halfRes)
        {
            const vec2 screenCenter(
                (clipPos.x + 1.0f) * halfRes.x,
                (1.0f - clipPos.y) * halfRes.y);

            const float paddedRadius = std::max(clipRadius * halfRes.y, 0.0f) + 1.5f;

            return ScreenAABB{
                ivec2(glm::floor(screenCenter - paddedRadius)),
                ivec2(glm::ceil(screenCenter + paddedRadius))};
        }

        template<GeometryType T>
        static ScreenAABB ComputeAABBFromCircles(const array<vec2, std::to_underlying(T)>& clipPositions,
            const array<float, std::to_underlying(T)>& clipRadii,
            const uvec2 screenRes)
        {
            const vec2 halfRes = 0.5f * static_cast<vec2>(screenRes);
            ScreenAABB totalAABB = {ivec2(INT32_MAX, INT32_MAX), ivec2(INT32_MIN, INT32_MIN)};

            for (uint i = 0; i < std::to_underlying(T); i++)
            {
                const ScreenAABB currentAABB = CircleToAABB(clipPositions[i], clipRadii[i], halfRes);
                totalAABB.Min = glm::min(totalAABB.Min, currentAABB.Min);
                totalAABB.Max = glm::max(totalAABB.Max, currentAABB.Max);
            }

            totalAABB.Min = glm::max(totalAABB.Min, ivec2(0, 0));
            totalAABB.Max = glm::min(totalAABB.Max, ivec2(screenRes));

            if (totalAABB.Min.x >= totalAABB.Max.x || totalAABB.Min.y >= totalAABB.Max.y)
                return {};

            return totalAABB;
        }

    private:
        static bool VertexOutsideCount(const vec4& pos, array<uint, NUM_FRUSTUM_PLANES>& outsideCounts, vec2& min, vec2& max, const vec2& resHalf);

        template<GeometryType T>
        static bool AnyOutsideFrustum(const array<uint, NUM_FRUSTUM_PLANES>& outsideCounts)
        {
            return std::ranges::any_of(outsideCounts, [](uint count) { return count == std::to_underlying(T); });
        }
    };
} // namespace Pierre
