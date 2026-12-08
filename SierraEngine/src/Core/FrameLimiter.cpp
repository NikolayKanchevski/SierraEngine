//
// Created by Nikolay Kanchevski on 08.06.24.
//

#include "FrameLimiter.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    FrameLimiter::FrameLimiter(const FrameLimiterCreateInfo& createInfo)
        : maxFrameRate(createInfo.maxFrameRate)
    {

    }

    /* --- POLLING METHODS --- */

    Sierra::TimeStep FrameLimiter::BeginFrame()
    {
        frameStartTime = Sierra::TimePoint::Now();
        return frameStartTime - lastFrameStartTime;
    }

    void FrameLimiter::EndFrame()
    {
        // Enforce frame limit if set
        if (maxFrameRate != 0)
        {
            // If frame time has been less than limit, sleep until it is time for next frame
            const Sierra::TimeStep expectedFrameTime = { 1'000.0 / static_cast<f64>(maxFrameRate) };
            if (const Sierra::TimeStep frameTime = Sierra::TimePoint::Now() - frameStartTime; frameTime < expectedFrameTime)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<i64>((expectedFrameTime - frameTime).milliseconds)));
            }
        }

        lastFrameStartTime = frameStartTime;
    }

    /* --- SETTER METHODS --- */

    void FrameLimiter::SetMaxFrameRate(const u32 frameRate)
    {
        maxFrameRate = frameRate;
    }

}