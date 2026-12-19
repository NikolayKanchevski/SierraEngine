//
// Created by Nikolay Kanchevski on 19.11.26.
//

#pragma once

#include <Sierra/src/Platform/PlatformContext.h>
#include <Sierra/src/Rendering/Device.h>
#include <Sierra/src/Utilities/TimeStep.h>

namespace SierraEngine
{

    struct FrameInfoPanelDrawInfo
    {
        const Sierra::PlatformContext& platformContext;
        Sierra::TimeStep frameTime = { };

        const Sierra::Device& device;
        std::optional<Sierra::TimeStep> drawTime = std::nullopt;
    };

    class FrameInfoPanel
    {
    public:
        /* --- CONSTRUCTORS --- */
        FrameInfoPanel() = default;

        /* --- POLLING METHODS --- */
        void Draw(const FrameInfoPanelDrawInfo& drawInfo);

    private:
        // Samples are taken at a fixed rate, so that graphs scroll at the same speed regardless of frame rate (here, covering the last ~2 seconds)
        constexpr static size SAMPLE_COUNT = 128;
        constexpr static f64 SAMPLE_RATE = 60.0;

        std::array<f32, SAMPLE_COUNT> frameTimeSamples = { };
        std::array<f32, SAMPLE_COUNT> drawTimeSamples = { };

        size currentSampleIndex = 0;
        f64 timeSinceLastSample = 0.0;

    };

}
