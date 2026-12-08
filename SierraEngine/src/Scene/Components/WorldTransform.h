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
        WorldTransform() noexcept = default;

        /* --- SETTER METHODS --- */
        void SetMatrix(const f32x4x4& matrix) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] const f32x4x4& GetMatrix() const noexcept { return matrix; }

        [[nodiscard]] f32x3 GetPosition() const noexcept { return matrix[3]; }
        [[nodiscard]] f32x3 GetForwardDirection() const noexcept { return glm::normalize(f32x3x3(matrix) * Transform::FORWARD_DIRECTION); }

        /* --- TYPE DATA --- */
        [[nodiscard]] constexpr static std::string_view GetName() { return "World Transform"; }

        /* --- COPY SEMANTICS --- */
        WorldTransform(const WorldTransform&) = delete;
        WorldTransform& operator=(const WorldTransform&) = delete;

        /* --- MOVE SEMANTICS --- */
        WorldTransform(WorldTransform&&) noexcept = default;
        WorldTransform& operator=(WorldTransform&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~WorldTransform() noexcept = default;

    private:
        f32x4x4 matrix = f32x4x4(1.0f);

    };

}