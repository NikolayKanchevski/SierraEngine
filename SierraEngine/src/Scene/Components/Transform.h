//
// Created by Nikolay Kanchevski on 27.10.24.
//

#pragma once

#include <Sierra/src/Core/Base.h>

#include "../../Core/API.h"

namespace SierraEngine
{

    struct SIERRA_ENGINE_API Transform
    {
        f32x3 position = { 0.0f, 0.0f, 0.0f };
        f32x3 rotation = { 0.0f, 0.0f, 0.0f };
        f32x3 scale = { 1.0f, 1.0f, 1.0f };
        bool enabled = true;

        /* --- GETTER METHODS --- */
        [[nodiscard]] f32x4x4 GetTransformationMatrix() const;
        [[nodiscard]] quat GetOrientation() const;

        [[nodiscard]] f32x3 GetForwardDirection() const { return GetOrientation() * FORWARD_DIRECTION; }
        [[nodiscard]] f32x3 GetBackwardDirection() const { return -GetForwardDirection(); }

        [[nodiscard]] f32x3 GetLeftDirection() const { return GetOrientation() * RIGHT_DIRECTION; }
        [[nodiscard]] f32x3 GetRightDirection() const { return -GetLeftDirection(); }

        [[nodiscard]] f32x3 GetUpDirection() const { return GetOrientation() * UP_DIRECTION; }
        [[nodiscard]] f32x3 GetDownDirection() const { return -GetUpDirection(); }

        /* --- CONSTANTS --- */
        constexpr static f32x3 FORWARD_DIRECTION = { 0.0f, 0.0f, 1.0f };
        constexpr static f32x3 BACKWARD_DIRECTION = -FORWARD_DIRECTION;

        constexpr static f32x3 RIGHT_DIRECTION = { 1.0f, 0.0f, 0.0f };
        constexpr static f32x3 LEFT_DIRECTION = -RIGHT_DIRECTION;

        constexpr static f32x3 UP_DIRECTION = { 0.0f, 1.0f, 0.0f };
        constexpr static f32x3 DOWN_DIRECTION = -UP_DIRECTION;
    };

    // Wrap each angle to [-180, 180) degrees
    [[nodiscard]] SIERRA_ENGINE_API f32x3 WrapDegrees(f32x3 degrees);

}
