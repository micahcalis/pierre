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

        // integer hash copied from Hugo Elias
        inline static float IntegerHash(uint n)
        {
            n = (n << 13U) ^ n;
            n = n * (n * n * 15731U + 0x789221U) + 0x1376312589U;
            return float(n & uint(0x7fffffffU)) / float(0x7fffffff);
        }

        inline static vec3 Hash13(int p, int seed)
        {
            uint p_u = uint(p);
            uint s_u = uint(seed);

            uint hx = p_u * 1619U ^ s_u * 31337U;
            uint hy = p_u * 31337U ^ s_u * 6971U;
            uint hz = p_u * 6971U ^ s_u * 2893U;

            return vec3(
                IntegerHash(hx),
                IntegerHash(hy),
                IntegerHash(hz));
        }
    };
} // namespace Pierre
