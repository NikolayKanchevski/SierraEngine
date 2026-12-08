//
// Created by Nikolay Kanchevski on 08.06.24.
//

#pragma once

#include <Sierra/src/Utilities/TimePoint.h>

#include "API.h"

namespace SierraEngine
{

    struct FrameLimiterCreateInfo
    {
        u32 maxFrameRate = 60;
    };

    class SIERRA_ENGINE_API FrameLimiter final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit FrameLimiter(const FrameLimiterCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        Sierra::TimeStep BeginFrame();
        void EndFrame();

        /* --- SETTER METHODS --- */
        void SetMaxFrameRate(u32 frameRate);

        /* --- GETTER METHODS --- */
        [[nodiscard]] u32 GetMaxFrameRate() const { return maxFrameRate; }
        [[nodiscard]] Sierra::TimePoint GetFrameStartTime() const { return frameStartTime; }

    private:
        u32 maxFrameRate = 0;
        Sierra::TimePoint frameStartTime;
        Sierra::TimePoint lastFrameStartTime;

    };

}
