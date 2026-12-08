//
// Created by Nikolay Kanchevski on 26.11.26.
//

#pragma once

#include "Transform.h"

namespace SierraEngine
{

    struct WorldTransform
    {
        f32x4x4 matrix = f32x4x4(1.0f);
        bool enabled = true;

        /* --- GETTER METHODS --- */
        [[nodiscard]] f32x3 GetPosition() const { return matrix[3]; }
        [[nodiscard]] f32x3 GetForwardDirection() const { return glm::normalize(f32x3x3(matrix) * Transform::FORWARD_DIRECTION); }
    };

}
