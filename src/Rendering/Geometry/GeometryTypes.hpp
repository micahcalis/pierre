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

        static constexpr ivec2 GetCenter(ScreenAABB a)
        {
            return ivec2((a.Min + a.Max) / 2);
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
} // namespace Pierre
