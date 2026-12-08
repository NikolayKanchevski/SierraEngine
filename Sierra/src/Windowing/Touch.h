//
// Created by Nikolay Kanchevski on 14.10.23.
//

#pragma once

#include "../Utilities/TimePoint.h"
#include "../Core/Handle.hpp"

namespace Sierra
{

    using TouchID = Handle<size, struct TouchIDTag>;

    enum class TouchType : bool
    {
        Press,
        Release
    };

    struct TouchCreateInfo
    {
        TouchID ID = TouchID(0);
        TouchType type = TouchType::Press;

        TimePoint tapTime = TimePoint::Now();
        f32 force = 0.0f;

        f32x2 position = { 0.0f, 0.0f };
        f32x2 lastPosition = position;
    };

    class SIERRA_API Touch
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit Touch(const TouchCreateInfo& createInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] TouchID GetID() const { return ID; }
        [[nodiscard]] TouchType GetType() const { return type; }

        [[nodiscard]] f32 GetForce() const { return force; }
        [[nodiscard]] TimePoint GetTapTime() const { return tapTime; }
        [[nodiscard]] TimeStep GetHoldDuration() const { return TimePoint::Now() - tapTime; }

        [[nodiscard]] f32x2 GetPosition() const { return position; }
        [[nodiscard]] f32x2 GetLastPosition() const { return lastPosition; }
        [[nodiscard]] f32x2 GetDeltaPosition() const { return position - lastPosition; }

        /* --- OPERATORS --- */
        [[nodiscard]] bool operator==(const Touch& other) const { return ID == other.ID; }
        [[nodiscard]] bool operator!=(const Touch& other) const { return !(*this == other); }

    private:
        TouchID ID = TouchID(0);
        TouchType type = TouchType::Press;

        TimePoint tapTime = TimePoint::Now();
        f32 force = 0.0f;

        f32x2 position = { 0.0f, 0.0f };
        f32x2 lastPosition = { 0.0f, 0.0f };

    };

}
