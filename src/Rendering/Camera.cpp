#include "Camera.hpp"
#include "glm/ext/matrix_clip_space.hpp"
#include "glm/ext/matrix_transform.hpp"

namespace Pierre
{
    Camera::Camera(uvec2 screenRes,
        vec3 position,
        vec3 forward,
        float fieldOfView,
        float nearMin,
        float farMax)
        : position(position)
        , forward(glm::normalize(forward))
        , fieldOfView(fieldOfView)
        , nearMin(nearMin)
        , farMax(farMax)
    {
        float aspect = static_cast<float>(screenRes.x) / static_cast<float>(screenRes.y);

        projectionMat = glm::perspective(glm::radians(fieldOfView),
            aspect,
            nearMin,
            farMax);

        vec3 right = glm::normalize(glm::cross(this->forward, vec3(0, 1, 0)));
        vec3 up = glm::normalize(glm::cross(right, this->forward));

        viewMat = glm::lookAt(position,
            position + forward,
            up);

        viewProjMat = projectionMat * viewMat;

        vec2 screenResFlt = static_cast<vec2>(screenRes);

        projectionMat2D = glm::ortho(-aspect,
            aspect,
            -1.0f,
            1.0f,
            -1.0f,
            1.0f);
    }
} // namespace Pierre
