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
        Transform() = default;

        /* --- SETTER METHODS --- */
        void SetPosition(f32x3 position);
        void SetRotation(f32x3 rotation);
        void SetScale(f32x3 scale);

        void SetPositionX(const f32 x) { SetPosition({ x, GetPositionY(), GetPositionZ() }); }
        void SetPositionY(const f32 y) { SetPosition({ GetPositionX(), y, GetPositionZ() }); }
        void SetPositionZ(const f32 z) { SetPosition({ GetPositionX(), GetPositionY(), z }); }

        void SetRotationX(const f32 x) { SetRotation({ x, GetRotationY(), GetRotationZ() }); }
        void SetRotationY(const f32 y) { SetRotation({ GetRotationX(), y, GetRotationZ() }); }
        void SetRotationZ(const f32 z) { SetRotation({ GetRotationX(), GetRotationY(), z }); }

        void SetScaleX(const f32 x) { SetScale({ x, GetScaleY(), GetScaleZ() }); }
        void SetScaleY(const f32 y) { SetScale({ GetScaleX(), y, GetScaleZ() }); }
        void SetScaleZ(const f32 z) { SetScale({ GetScaleX(), GetScaleY(), z }); }

        /* --- GETTER METHODS --- */
        [[nodiscard]] f32x4x4 GetTransformationMatrix() const;
        [[nodiscard]] quat GetOrientation() const;

        [[nodiscard]] f32x3 GetPosition() const { return position; }
        [[nodiscard]] f32x3 GetRotation() const { return rotation; }
        [[nodiscard]] f32x3 GetScale() const { return scale; }

        [[nodiscard]] f32 GetPositionX() const { return GetPosition().x; }
        [[nodiscard]] f32 GetPositionY() const { return GetPosition().y; }
        [[nodiscard]] f32 GetPositionZ() const { return GetPosition().z; }

        [[nodiscard]] f32 GetRotationX() const { return GetRotation().x; }
        [[nodiscard]] f32 GetRotationY() const { return GetRotation().y; }
        [[nodiscard]] f32 GetRotationZ() const { return GetRotation().z; }

        [[nodiscard]] f32 GetScaleX() const { return GetScale().x; }
        [[nodiscard]] f32 GetScaleY() const { return GetScale().y; }
        [[nodiscard]] f32 GetScaleZ() const { return GetScale().z; }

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

        /* --- TYPE DATA --- */
        [[nodiscard]] constexpr static std::string_view GetName() { return "Transform"; }

    private:
        f32x3 position = { 0.0f, 0.0f, 0.0f };
        f32x3 rotation = { 0.0f, 0.0f, 0.0f };
        f32x3 scale = { 1.0f, 1.0f, 1.0f };

    };

}