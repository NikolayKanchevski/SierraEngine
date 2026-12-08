//
// Created by Nikolay Kanchevski on 25.10.24.
//

#include "Camera.h"

namespace SierraEngine
{

    /* --- GETTER METHODS --- */

    f32x4x4 Camera::GetViewMatrix(const Transform& eye) const
    {
        return glm::lookAt(eye.position, eye.position + eye.GetForwardDirection(), Transform::UP_DIRECTION);
    }

    f32x4x4 Camera::GetProjectionMatrix(const f32 width, const f32 height) const
    {
        const f32 aspect = width / height;
        switch (projectionType)
        {
            case ProjectionType::Perspective:
            {
                return glm::perspective(glm::radians(fieldOfView), aspect, nearClip, farClip);
            }
            case ProjectionType::Orthographic:
            {
                const f32 orthographicSize = height / 64.0f;
                const f32 orthographicWidth = orthographicSize * aspect;
                const f32 orthographicHeight = orthographicSize;

                return glm::ortho(-orthographicWidth * 0.5f, orthographicWidth * 0.5f, -orthographicHeight * 0.5f, orthographicHeight * 0.5f, nearClip, farClip);
            }
        }

        std::unreachable();
    }

}