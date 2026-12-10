#pragma once

#include "../Core.hpp"

namespace Pierre
{
    class Math
    {
    public:
        static inline float LinearToSRGB(float c)
        {
            c = glm::clamp(c, 0.0f, 1.0f);
            return (c <= 0.0031308f)
                ? (12.92f * c)
                : (1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f);
        }

        static inline vec3 LinearToSRGB(const vec3& linearColor)
        {
            return vec3(
                LinearToSRGB(linearColor.r),
                LinearToSRGB(linearColor.g),
                LinearToSRGB(linearColor.b));
        }

        static inline vec2 RotateAround2D(vec2 uv,
            float angle,
            vec2 center = vec2(0))
        {
            float s = sin(angle);
            float c = cos(angle);
            mat2x2 rotMat = {c, -s, s, c};

            uv -= center;
            uv = rotMat * uv;
            uv += center;

            return uv;
        }

        static inline float EdgeFunction(const vec2& a, const vec2& b, const vec2& p)
        {
            return (p.x - a.x) * (b.y - a.y) - (p.y - a.y) * (b.x - a.x);
        }
    };
} // namespace Pierre
