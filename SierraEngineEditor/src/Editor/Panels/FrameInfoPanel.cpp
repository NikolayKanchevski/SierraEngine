//
// Created by Nikolay Kanchevski on 19.11.26.
//

#include "FrameInfoPanel.h"

#include <numeric>

namespace SierraEngine
{

    namespace
    {
        constexpr f32 GRAPH_HEIGHT = 80.0f;

        [[nodiscard]] f32 GetAverage(const std::span<const f32> samples) noexcept
        {
            return std::accumulate(samples.begin(), samples.end(), 0.0f) / static_cast<f32>(samples.size());
        }

        void DrawGraph(const char* label, const std::span<const f32> samples, const size oldestSampleIndex, const bool drawFramesPerSecond = false)
        {
            const f32 highestSample = *std::ranges::max_element(samples);
            const f32 average = GetAverage(samples);


            const u32 framesPerSecond = average > 0.0f ? static_cast<u32>(1000.0f / average) : 0U;
            const std::string overlay = SR_FORMAT("Average: {0:.3f} ms{1}", average, drawFramesPerSecond ? SR_FORMAT(" | {0} FPS", framesPerSecond) : "");

            ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
            ImGui::PlotLines(label, samples.data(), static_cast<int>(samples.size()), static_cast<int>(oldestSampleIndex), overlay.c_str(), 0.0f, glm::max(highestSample * 1.25f, 0.001f), { 0.0f, GRAPH_HEIGHT });
        }

        void DrawMemoryUsage(const char* label, const u64 usedMemorySize, const u64 budgetMemorySize)
        {
            // Show how much of its budget memory is used
            constexpr f64 BYTES_IN_MEGABYTE = 1024.0 * 1024.0;
            const f64 usedMegabytes = static_cast<f64>(usedMemorySize) / BYTES_IN_MEGABYTE;
            const f64 budgetMegabytes = static_cast<f64>(budgetMemorySize) / BYTES_IN_MEGABYTE;
            ImGui::Text("%s: %.1f / %.1f MB", label, usedMegabytes, budgetMegabytes);

            const f32 usedFraction = budgetMegabytes > 0.0 ? static_cast<f32>(usedMegabytes / budgetMegabytes) : 0.0f;
            const std::string overlay = SR_FORMAT("{0:.1f}%", usedFraction * 100.0f);
            ImGui::ProgressBar(usedFraction, { ImGui::GetContentRegionAvail().x, 0.0f }, overlay.c_str());
        }
    }

    /* --- POLLING METHODS --- */

    void FrameInfoPanel::Draw(const FrameInfoPanelDrawInfo& drawInfo) noexcept
    {
        const f32 frameMilliseconds = static_cast<f32>(drawInfo.frameTime.GetDuration(Sierra::TimeStepUnit::Milliseconds));
        const f32 drawMilliseconds = drawInfo.drawTime.has_value() ? static_cast<f32>(drawInfo.drawTime->GetDuration(Sierra::TimeStepUnit::Milliseconds)) : 0.0f;

        // Record a sample for every interval elapsed since the last one (at most a full history's worth, so a long hitch does not stall here)
        timeSinceLastSample += drawInfo.frameTime.GetDuration(Sierra::TimeStepUnit::Seconds);
        for (size i = 0; timeSinceLastSample >= 1.0 / SAMPLE_RATE && i < SAMPLE_COUNT; i++)
        {
            frameTimeSamples[currentSampleIndex] = frameMilliseconds;
            drawTimeSamples[currentSampleIndex] = drawMilliseconds;

            currentSampleIndex = (currentSampleIndex + 1) % SAMPLE_COUNT;
            timeSinceLastSample -= 1.0 / SAMPLE_RATE;
        }
        timeSinceLastSample = std::fmod(timeSinceLastSample, 1.0 / SAMPLE_RATE);

        if (ImGui::Begin("Frame Info", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_NoNav))
        {
            const u32 framesPerSecond = frameMilliseconds > 0.0f ? static_cast<u32>(1000.0f / frameMilliseconds) : 0U;
            ImGui::Text("CPU Frame Time: %.3f ms (%u FPS)", static_cast<double>(frameMilliseconds), framesPerSecond);
            DrawGraph("##FrameTimeGraph", frameTimeSamples, currentSampleIndex, true);

            ImGui::Separator();

            if (drawInfo.drawTime.has_value())
            {
                ImGui::Text("GPU Draw Time: %.3f ms", static_cast<double>(drawMilliseconds));
                DrawGraph("##DrawTimeGraph", drawTimeSamples, currentSampleIndex);
            }
            else
            {
                ImGui::TextUnformatted("GPU Draw Time: Unavailable");
            }

            ImGui::Separator();

            DrawMemoryUsage("RAM", drawInfo.hostMemoryUsage.usedMemorySize, drawInfo.hostMemoryUsage.budgetMemorySize);

            // Device memory is shared system memory on integrated GPUs
            DrawMemoryUsage("GPU Memory", drawInfo.deviceMemoryUsage.usedMemorySize, drawInfo.deviceMemoryUsage.budgetMemorySize);
        }
        ImGui::End();
    }

}
