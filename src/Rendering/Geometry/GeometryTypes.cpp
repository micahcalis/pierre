#include "GeometryTypes.hpp"

namespace Pierre
{
    TriangleRasterizeHandle::TriangleRasterizeHandle(const array<vec4, 3>& clipSpacePos,
        const uvec2 screenRes,
        const bool doubleSided)
    {
        const vec2 halfRes = 0.5f * static_cast<vec2>(screenRes);

        for (uint i = 0; i < 3; i++)
        {
            invW[i] = 1.0f / clipSpacePos[i].w;
            ndcDepth[i] = clipSpacePos[i].z * invW[i];

            screenPos[i] = vec2((clipSpacePos[i].x * invW[i] + 1.0f) * halfRes.x,
                (1.0f - clipSpacePos[i].y * invW[i]) * halfRes.y);
        }

        float areaSquared = EdgeFunction(screenPos[0], screenPos[1], screenPos[2]);

        if (std::abs(areaSquared) < 1e-6f)
            return; // triangle to small to rasterize = invalid

        if (areaSquared < 0.0f) // looking at triangle backside
        {
            if (!doubleSided)
                return;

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
} // namespace Pierre
