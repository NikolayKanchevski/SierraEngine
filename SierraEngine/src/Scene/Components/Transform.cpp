//
// Created by Nikolay Kanchevski on 27.10.24.
//

#include "Transform.h"

namespace SierraEngine
{

    /* --- GETTER METHODS --- */

    f32x4x4 Transform::GetTransformationMatrix() const
    {
        return glm::translate(f32x4x4(1.0f), position) * glm::toMat4(GetOrientation()) * glm::scale(f32x4x4(1.0f), scale);
    }

    quat Transform::GetOrientation() const
    {
        // Roll is applied first, then pitch, then yaw, so that yaw always turns around the world's up axis and pitch around the transform's own sideways one (angles are negated, so that positive yaw and pitch turn right and up)
        return glm::angleAxis(glm::radians(-rotation.x), UP_DIRECTION) * glm::angleAxis(glm::radians(-rotation.y), RIGHT_DIRECTION) * glm::angleAxis(glm::radians(-rotation.z), FORWARD_DIRECTION);
    }

    /* --- FUNCTIONS --- */

    f32x3 WrapDegrees(const f32x3 degrees)
    {
        return degrees - 360.0f * glm::floor((degrees + 180.0f) / 360.0f);
    }

}