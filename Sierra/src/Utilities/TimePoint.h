//
// Created by Nikolay Kanchevski on 15.11.26.
//

#pragma once

#include "TimeStep.h"

namespace Sierra
{

    enum class Day : u8
    {
        Monday,
        Tuesday,
        Wednesday,
        Thursday,
        Friday,
        Saturday,
        Sunday
    };

    enum class Month : u8
    {
        January,
        February,
        March,
        April,
        May,
        June,
        July,
        August,
        September,
        October,
        November,
        December
    };

    struct SIERRA_API TimePoint
    {
        std::chrono::system_clock::time_point time = { };

        /* --- CONSTRUCTORS --- */
        [[nodiscard]] static TimePoint Now();

        /* --- GETTER METHODS --- */
        [[nodiscard]] u8 GetSecond() const;
        [[nodiscard]] u8 GetMinute() const;
        [[nodiscard]] u8 GetHour() const;
        [[nodiscard]] Month GetMonth() const;
        [[nodiscard]] u8 GetDay() const;
        [[nodiscard]] u16 GetYear() const;
        [[nodiscard]] Day GetWeekDay() const;
        [[nodiscard]] u16 GetYearDay() const;

        /* --- OPERATORS --- */
        [[nodiscard]] auto operator<=>(const TimePoint&) const = default;
        [[nodiscard]] TimePoint operator+(TimeStep step) const;
        [[nodiscard]] TimePoint operator-(TimeStep step) const;
        [[nodiscard]] TimeStep operator-(TimePoint other) const;
    };

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API std::string TimePointToString(TimePoint timePoint);

}