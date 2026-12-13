#include "GeometryFunctions.hpp"

namespace Pierre
{
    static const float W_EPSILON = 1e-5f;

    bool GeometryFunctions::VertexOutsideCount(const vec4& pos,
        array<uint, NUM_FRUSTUM_PLANES>& outsideCounts,
        vec2& min,
        vec2& max,
        const vec2& resHalf)
    {
        if (pos.w <= W_EPSILON)
            return false;

        outsideCounts[(uint)FrustumPlane::Left] += (pos.x < -pos.w) ? 1u : 0u;
        outsideCounts[(uint)FrustumPlane::Right] += (pos.x > pos.w) ? 1u : 0u;
        outsideCounts[(uint)FrustumPlane::Bottom] += (pos.y < -pos.w) ? 1u : 0u;
        outsideCounts[(uint)FrustumPlane::Top] += (pos.y > pos.w) ? 1u : 0u;
        outsideCounts[(uint)FrustumPlane::Near] += (pos.z < -pos.w) ? 1u : 0u;
        outsideCounts[(uint)FrustumPlane::Far] += (pos.z > pos.w) ? 1u : 0u;

        const float invW = 1.0f / pos.w;
        const float screenX = (pos.x * invW + 1.0f) * resHalf.x;
        const float screenY = (1.0f - pos.y * invW) * resHalf.y;

        min = vec2(std::min(min.x, screenX), std::min(min.y, screenY));
        max = vec2(std::max(max.x, screenX), std::max(max.y, screenY));

        return true;
    }
} // namespace Pierre
