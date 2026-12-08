//
// Created by Nikolay Kanchevski on 25.09.23.
//

#pragma once

#include "../Core/Base.h"

namespace Sierra
{

    enum class TimeStepUnit : u8
    {
        Nanoseconds,
        Microseconds,
        Milliseconds,
        Seconds,
        Minutes,
        Hours,
        Days,
        Weeks,
        Months,
        Years
    };

    struct SIERRA_API TimeStep
    {
        f64 milliseconds = 0.0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] f64 GetDuration(TimeStepUnit unit) const;

        /* --- OPERATORS --- */
        [[nodiscard]] auto operator<=>(const TimeStep&) const = default;
        [[nodiscard]] TimeStep operator+(const TimeStep other) const { return { milliseconds + other.milliseconds }; }
        [[nodiscard]] TimeStep operator-(const TimeStep other) const { return { milliseconds - other.milliseconds }; }
        [[nodiscard]] operator f32() const { return static_cast<f32>(GetDuration(TimeStepUnit::Seconds)); }
    };

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API std::string TimeStepToString(TimeStep timeStep);

}
