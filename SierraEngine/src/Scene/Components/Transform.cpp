//
// Created by Nikolay Kanchevski on 27.10.24.
//

#include "Transform.h"

namespace SierraEngine
{

    /* --- SETTER METHODS --- */

    void Transform::SetPosition(const Vector3 givenPosition) noexcept
    {
        position = givenPosition;
    }

    void Transform::SetRotation(const Vector3 givenRotation) noexcept
    {
        rotation = glm::mod(givenRotation, 360.0f);
    }

    void Transform::SetScale(const Vector3 givenScale) noexcept
    {
        scale = givenScale;
    }

    /* --- GETTER METHODS --- */

    Matrix4x4 Transform::GetTransformationMatrix() const noexcept
    {
        return glm::translate(Matrix4x4(1.0f), position) * glm::toMat4(GetOrientation()) * glm::scale(Matrix4x4(1.0f), scale);
    }

    Quaternion32 Transform::GetOrientation() const noexcept
    {
        // Roll is applied first, then pitch, then yaw, so that yaw always turns around the world's up axis and pitch around the transform's own sideways one (angles are negated, so that positive yaw and pitch turn right and up)
        return glm::angleAxis(glm::radians(-rotation.x), UP_DIRECTION) * glm::angleAxis(glm::radians(-rotation.y), RIGHT_DIRECTION) * glm::angleAxis(glm::radians(-rotation.z), FORWARD_DIRECTION);
    }

}