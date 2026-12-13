#pragma once

#include "Core.hpp"

namespace Pierre
{
    class Camera
    {
    private:
        vec3 position = vec3(0);
        vec3 forward = vec3(0, 0, 1);
        float fieldOfView = 60;
        float nearMin = 0.05f;
        float farMax = 1000.0f;
        mat4x4 projectionMat{};
        mat4x4 viewMat{};
        mat4x4 viewProjMat{};
        mat4x4 projectionMat2D{};

    public:
        Camera() = default;

        Camera(uvec2 screenRes,
            vec3 position = vec3(0),
            vec3 forward = vec3(0, 0, 1),
            float fieldOfView = 60,
            float nearMin = 0.05f,
            float farMax = 1000.0f);

        [[nodiscard]] mat4x4 GetProjectionMat() const { return projectionMat; }
        [[nodiscard]] mat4x4 GetViewMat() const { return viewMat; }
        [[nodiscard]] mat4x4 GetViewProjMat() const { return viewProjMat; }
        [[nodiscard]] mat4x4 Get2DProjectionMat() const { return projectionMat2D; }
    };
} // namespace Pierre
