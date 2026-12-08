//
// Created by Nikolay Kanchevski on 25.10.24.
//

#include "Camera.h"

namespace SierraEngine
{

    /* --- SETTER METHODS --- */

    void Camera::SetProjectionType(const ProjectionType givenProjectionType)
    {
        projectionType = givenProjectionType;
    }

    void Camera::SetNearClip(const f32 givenNearClip)
    {
        nearClip = givenNearClip;
    }

    void Camera::SetFarClip(const f32 givenFarClip)
    {
        farClip = givenFarClip;
    }

    void Camera::SetFieldOfView(const f32 givenFieldOfView)
    {
        fieldOfView = givenFieldOfView;
    }

    /* --- SETTER METHODS --- */

    f32x4x4 Camera::GetViewMatrix(const Transform& eye) const noexcept
    {
        return glm::lookAt(eye.GetPosition(), eye.GetPosition() + eye.GetForwardDirection(), Transform::UP_DIRECTION);
    }

    f32x4x4 Camera::GetProjectionMatrix(const f32 width, const f32 height) const noexcept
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

        return f32x4x4(1.0f);
    }

}