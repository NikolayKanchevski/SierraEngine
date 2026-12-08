//
// Created by Nikolay Kanchevski on 26.11.26.
//

#pragma once

#include "../Component.h"

#include "Transform.h"

namespace SierraEngine
{

    class SIERRA_ENGINE_API WorldTransform final : public Component
    {
    public:
        /* --- CONSTRUCTORS --- */
        WorldTransform() = default;

        /* --- SETTER METHODS --- */
        void SetMatrix(const f32x4x4& matrix);

        /* --- GETTER METHODS --- */
        [[nodiscard]] const f32x4x4& GetMatrix() const { return matrix; }

        [[nodiscard]] f32x3 GetPosition() const { return matrix[3]; }
        [[nodiscard]] f32x3 GetForwardDirection() const { return glm::normalize(f32x3x3(matrix) * Transform::FORWARD_DIRECTION); }

        /* --- TYPE DATA --- */
        [[nodiscard]] constexpr static std::string_view GetName() { return "World Transform"; }

    private:
        f32x4x4 matrix = f32x4x4(1.0f);

    };

}