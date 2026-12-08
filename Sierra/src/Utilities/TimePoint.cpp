//
// Created by Nikolay Kanchevski on 15.11.26.
//

#include "TimePoint.h"

namespace Sierra
{

    namespace
    {
        tm ToLocalTime(const std::chrono::system_clock::time_point timePoint)
        {
            const time_t rawTime = std::chrono::system_clock::to_time_t(timePoint);

            tm localTime = { };
            #if SR_PLATFORM_WINDOWS
                localtime_s(&localTime, &rawTime);
            #else
                localtime_r(&rawTime, &localTime);
            #endif

            return localTime;
        }

        std::chrono::system_clock::duration ToClockDuration(const TimeStep step)
        {
            return std::chrono::round<std::chrono::system_clock::duration>(std::chrono::duration<f64, std::milli>(step.milliseconds));
        }
    }

    /* --- CONSTRUCTORS --- */
    TimePoint TimePoint::Now()
    {
        return { std::chrono::system_clock::now() };
    }

    /* --- GETTER METHODS --- */

    u8 TimePoint::GetSecond() const
    {
        return static_cast<u8>(ToLocalTime(time).tm_sec);
    }

    u8 TimePoint::GetMinute() const
    {
        return static_cast<u8>(ToLocalTime(time).tm_min);
    }

    u8 TimePoint::GetHour() const
    {
        return static_cast<u8>(ToLocalTime(time).tm_hour);
    }

    Month TimePoint::GetMonth() const
    {
        return static_cast<Month>(ToLocalTime(time).tm_mon);
    }

    u8 TimePoint::GetDay() const
    {
        return static_cast<u8>(ToLocalTime(time).tm_mday);
    }

    u16 TimePoint::GetYear() const
    {
        return static_cast<u16>(ToLocalTime(time).tm_year + 1900);
    }

    Day TimePoint::GetWeekDay() const
    {
        const i32 weekDay = ToLocalTime(time).tm_wday;
        return weekDay == 0 ? Day::Sunday : static_cast<Day>(weekDay - 1);
    }

    u16 TimePoint::GetYearDay() const
    {
        return static_cast<u16>(ToLocalTime(time).tm_yday + 1);
    }

    /* --- OPERATORS --- */

    TimePoint TimePoint::operator+(const TimeStep step) const
    {
        return { time + ToClockDuration(step) };
    }

    TimePoint TimePoint::operator-(const TimeStep step) const
    {
        return { time - ToClockDuration(step) };
    }

    TimeStep TimePoint::operator-(const TimePoint other) const
    {
        return { std::chrono::duration<f64, std::milli>(time - other.time).count() };
    }

    /* --- CONVERSIONS --- */

    std::string TimePointToString(const TimePoint timePoint)
    {
        return SR_FORMAT(
            "{0:02}/{1:02}/{2:04} {3:02}:{4:02}:{5:02}",
            static_cast<u32>(timePoint.GetDay()), static_cast<u32>(timePoint.GetMonth()) + 1, static_cast<u32>(timePoint.GetYear()),
            static_cast<u32>(timePoint.GetHour()), static_cast<u32>(timePoint.GetMinute()), static_cast<u32>(timePoint.GetSecond())
        );
    }

}
