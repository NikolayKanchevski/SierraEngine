//
// Created by Nikolay Kanchevski on 27.10.24.
//

#pragma once

#include <Sierra/src/Core/Base.h>

#include "../Component.h"

namespace SierraEngine
{

    class SIERRA_ENGINE_API Transform final : public Component
    {
    public:
        /* --- CONSTRUCTORS --- */
        Transform() noexcept = default;

        /* --- SETTER METHODS --- */
        void SetPosition(f32x3 position) noexcept;
        void SetRotation(f32x3 rotation) noexcept;
        void SetScale(f32x3 scale) noexcept;

        void SetPositionX(const f32 x) noexcept { SetPosition({ x, GetPositionY(), GetPositionZ() }); }
        void SetPositionY(const f32 y) noexcept { SetPosition({ GetPositionX(), y, GetPositionZ() }); }
        void SetPositionZ(const f32 z) noexcept { SetPosition({ GetPositionX(), GetPositionY(), z }); }

        void SetRotationX(const f32 x) noexcept { SetRotation({ x, GetRotationY(), GetRotationZ() }); }
        void SetRotationY(const f32 y) noexcept { SetRotation({ GetRotationX(), y, GetRotationZ() }); }
        void SetRotationZ(const f32 z) noexcept { SetRotation({ GetRotationX(), GetRotationY(), z }); }

        void SetScaleX(const f32 x) noexcept { SetScale({ x, GetScaleY(), GetScaleZ() }); }
        void SetScaleY(const f32 y) noexcept { SetScale({ GetScaleX(), y, GetScaleZ() }); }
        void SetScaleZ(const f32 z) noexcept { SetScale({ GetScaleX(), GetScaleY(), z }); }

        /* --- GETTER METHODS --- */
        [[nodiscard]] f32x4x4 GetTransformationMatrix() const noexcept;
        [[nodiscard]] quat GetOrientation() const noexcept;

        [[nodiscard]] f32x3 GetPosition() const noexcept { return position; }
        [[nodiscard]] f32x3 GetRotation() const noexcept { return rotation; }
        [[nodiscard]] f32x3 GetScale() const noexcept { return scale; }

        [[nodiscard]] f32 GetPositionX() const noexcept { return GetPosition().x; }
        [[nodiscard]] f32 GetPositionY() const noexcept { return GetPosition().y; }
        [[nodiscard]] f32 GetPositionZ() const noexcept { return GetPosition().z; }

        [[nodiscard]] f32 GetRotationX() const noexcept { return GetRotation().x; }
        [[nodiscard]] f32 GetRotationY() const noexcept { return GetRotation().y; }
        [[nodiscard]] f32 GetRotationZ() const noexcept { return GetRotation().z; }

        [[nodiscard]] f32 GetScaleX() const noexcept { return GetScale().x; }
        [[nodiscard]] f32 GetScaleY() const noexcept { return GetScale().y; }
        [[nodiscard]] f32 GetScaleZ() const noexcept { return GetScale().z; }

        [[nodiscard]] f32x3 GetForwardDirection() const noexcept { return GetOrientation() * FORWARD_DIRECTION; }
        [[nodiscard]] f32x3 GetBackwardDirection() const noexcept { return -GetForwardDirection(); }

        [[nodiscard]] f32x3 GetLeftDirection() const noexcept { return GetOrientation() * RIGHT_DIRECTION; }
        [[nodiscard]] f32x3 GetRightDirection() const noexcept { return -GetLeftDirection(); }

        [[nodiscard]] f32x3 GetUpDirection() const noexcept { return GetOrientation() * UP_DIRECTION; }
        [[nodiscard]] f32x3 GetDownDirection() const noexcept { return -GetUpDirection(); }

        /* --- CONSTANTS --- */
        constexpr static f32x3 FORWARD_DIRECTION = { 0.0f, 0.0f, 1.0f };
        constexpr static f32x3 BACKWARD_DIRECTION = -FORWARD_DIRECTION;

        constexpr static f32x3 RIGHT_DIRECTION = { 1.0f, 0.0f, 0.0f };
        constexpr static f32x3 LEFT_DIRECTION = -RIGHT_DIRECTION;

        constexpr static f32x3 UP_DIRECTION = { 0.0f, 1.0f, 0.0f };
        constexpr static f32x3 DOWN_DIRECTION = -UP_DIRECTION;

        /* --- TYPE DATA --- */
        [[nodiscard]] constexpr static std::string_view GetName() { return "Transform"; }

        /* --- COPY SEMANTICS --- */
        Transform(const Transform&) = delete;
        Transform& operator=(const Transform&) = delete;

        /* --- MOVE SEMANTICS --- */
        Transform(Transform&&) noexcept = default;
        Transform& operator=(Transform&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~Transform() noexcept = default;

    private:
        f32x3 position = { 0.0f, 0.0f, 0.0f };
        f32x3 rotation = { 0.0f, 0.0f, 0.0f };
        f32x3 scale = { 1.0f, 1.0f, 1.0f };

    };

}