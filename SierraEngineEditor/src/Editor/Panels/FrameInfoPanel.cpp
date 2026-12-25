//
// Created by Nikolay Kanchevski on 19.11.26.
//

#include "FrameInfoPanel.h"

#include <numeric>

#include "../Widgets/ImGuiWidgets.h"

namespace SierraEngine
{

    namespace
    {
        constexpr f32x4 HOST_COLOR = { 0.33f, 0.67f, 0.86f, 1.0f };
        constexpr f32x4 DEVICE_COLOR = { 0.68f, 0.55f, 0.95f, 1.0f };
        constexpr f32x4 LABEL_COLOR = { 0.62f, 0.62f, 0.62f, 1.0f };

        constexpr f32x4 GOOD_COLOR = { 0.40f, 0.78f, 0.48f, 1.0f };
        constexpr f32x4 WARNING_COLOR = { 0.95f, 0.72f, 0.30f, 1.0f };
        constexpr f32x4 CRITICAL_COLOR = { 0.92f, 0.36f, 0.36f, 1.0f };

        constexpr std::array PROPERTY_LABELS = { "Frame Time", "Memory", "Name", "Backend", "Draw Time" };

        [[nodiscard]] f32x4 WithAlpha(f32x4 color, const f32 alpha)
        {
            color.w = alpha;
            return color;
        }

        [[nodiscard]] f32 GetAverage(const std::span<const f32> samples)
        {
            return std::accumulate(samples.begin(), samples.end(), 0.0f) / static_cast<f32>(samples.size());
        }

        [[nodiscard]] f32x4 GetFramesPerSecondColor(const u32 framesPerSecond)
        {
            if (framesPerSecond >= 55) return GOOD_COLOR;
            if (framesPerSecond >= 28) return WARNING_COLOR;
            return CRITICAL_COLOR;
        }

        [[nodiscard]] f32x4 GetMemoryUsageColor(const f32 usedFraction)
        {
            if (usedFraction < 0.75f) return GOOD_COLOR;
            if (usedFraction < 0.90f) return WARNING_COLOR;
            return CRITICAL_COLOR;
        }

        [[nodiscard]] std::string FormatMemorySize(const u64 memorySize)
        {
            constexpr f64 BYTES_IN_MEGABYTE = 1024.0 * 1024.0;
            constexpr f64 BYTES_IN_GIGABYTE = BYTES_IN_MEGABYTE * 1024.0;

            const f64 bytes = static_cast<f64>(memorySize);
            if (bytes >= BYTES_IN_GIGABYTE) return SR_FORMAT("{0:.2f} GB", bytes / BYTES_IN_GIGABYTE);
            return SR_FORMAT("{0:.0f} MB", bytes / BYTES_IN_MEGABYTE);
        }

        [[nodiscard]] bool BeginSection(const char* label)
        {
            const ImGuiStyle& style = ImGui::GetStyle();
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, { style.FramePadding.x * 1.5f, style.FramePadding.y * 1.5f });
            const bool open = ImGui::TreeNodeEx(label, ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_FramePadding);
            ImGui::PopStyleVar();
            return open;
        }

        void EndSection()
        {
            ImGui::TreePop();
            ImGui::Spacing();
        }

        void PropertyText(const std::string_view text, const f32x4 color = ImGui::GetStyleColorVec4(ImGuiCol_Text))
        {
            ImGui::AlignTextToFramePadding();
            ImGui::PushStyleColor(ImGuiCol_Text, color);
            ImGui::TextUnformatted(text.data(), text.data() + text.size());
            ImGui::PopStyleColor();
        }

        void DrawMemoryUsage(const u64 usedMemorySize, const u64 budgetMemorySize)
        {
            if (budgetMemorySize == 0)
            {
                PropertyText("Unavailable", ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                return;
            }

            const f32 usedFraction = glm::clamp(static_cast<f32>(static_cast<f64>(usedMemorySize) / static_cast<f64>(budgetMemorySize)), 0.0f, 1.0f);
            const std::string overlay = SR_FORMAT("{0} / {1}  ({2:.0f}%)", FormatMemorySize(usedMemorySize), FormatMemorySize(budgetMemorySize), usedFraction * 100.0f);
            ImGuiWidgets::ProgressBar(usedFraction, { .overlay = overlay, .color = WithAlpha(GetMemoryUsageColor(usedFraction), 0.70f) });
        }
    }

    /* --- POLLING METHODS --- */

    void FrameInfoPanel::Draw(const FrameInfoPanelDrawInfo& drawInfo)
    {
        const f32 frameMilliseconds = static_cast<f32>(drawInfo.frameTime.milliseconds);
        const f32 drawMilliseconds = drawInfo.drawTime.has_value() ? static_cast<f32>(drawInfo.drawTime->milliseconds) : 0.0f;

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
            // Values are averaged over the graphs' history, as per-frame ones flicker too much to read
            const f32 averageFrameMilliseconds = GetAverage(frameTimeSamples);
            const u32 framesPerSecond = averageFrameMilliseconds > 0.0f ? static_cast<u32>(std::lround(1000.0f / averageFrameMilliseconds)) : 0U;

            // Tables of all sections share the width of the widest label, so their values line up
            f32 labelColumnWidth = 0.0f;
            for (const char* label : PROPERTY_LABELS) labelColumnWidth = glm::max(labelColumnWidth, ImGui::CalcTextSize(label).x);

            const ImGuiPropertyTableInfo tableInfo = { .tableFlags = ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_BordersInner, .labelColumnWidth = labelColumnWidth };
            const ImGuiPropertyInfo propertyInfo = { .labelColor = LABEL_COLOR };
            const ImVec2 cellPadding = ImGui::GetStyle().CellPadding * 2.0f;

            if (BeginSection("Host"))
            {
                ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, cellPadding);
                if (ImGuiWidgets::BeginPropertyTable(tableInfo))
                {
                    ImGuiWidgets::BeginProperty("Frame Time", propertyInfo);
                    {
                        PropertyText(SR_FORMAT("{0:.2f} ms |", averageFrameMilliseconds));
                        ImGui::SameLine();
                        PropertyText(SR_FORMAT("{0} FPS", framesPerSecond), GetFramesPerSecondColor(framesPerSecond));
                    }
                    ImGuiWidgets::EndProperty();

                    ImGuiWidgets::BeginProperty("Memory", propertyInfo);
                    {
                        const Sierra::HostMemoryUsage hostMemoryUsage = drawInfo.platformContext.GetMemoryUsage();
                        DrawMemoryUsage(hostMemoryUsage.usedMemorySize, hostMemoryUsage.budgetMemorySize);
                    }
                    ImGuiWidgets::EndProperty();

                    ImGuiWidgets::EndPropertyTable();
                }
                ImGui::PopStyleVar();

                ImGuiWidgets::Graph("CPU##FrameTimeGraph", frameTimeSamples, { .oldestSampleIndex = currentSampleIndex, .sampleRate = SAMPLE_RATE, .unit = "ms", .color = HOST_COLOR });
                EndSection();
            }

            if (BeginSection("Device"))
            {
                ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, cellPadding);
                if (ImGuiWidgets::BeginPropertyTable(tableInfo))
                {
                    ImGuiWidgets::BeginProperty("Name", propertyInfo);
                    PropertyText(drawInfo.device.GetHardwareName());
                    ImGuiWidgets::EndProperty();

                    ImGuiWidgets::BeginProperty("Backend", propertyInfo);
                    ImGuiWidgets::Badge(RenderingBackendTypeToString(drawInfo.device.GetBackendType()), { .color = DEVICE_COLOR });
                    ImGuiWidgets::EndProperty();

                    ImGuiWidgets::BeginProperty("Memory", propertyInfo);
                    {
                        // Device memory is shared system memory on integrated GPUs
                        const Sierra::DeviceMemoryUsage deviceMemoryUsage = drawInfo.device.GetMemoryUsage();
                        DrawMemoryUsage(deviceMemoryUsage.usedMemorySize, deviceMemoryUsage.budgetMemorySize);
                    }
                    ImGuiWidgets::EndProperty();

                    ImGuiWidgets::BeginProperty("Draw Time", propertyInfo);
                    if (drawInfo.drawTime.has_value()) PropertyText(SR_FORMAT("{0:.2f} ms", GetAverage(drawTimeSamples)));
                    else PropertyText("Unavailable", ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                    ImGuiWidgets::EndProperty();

                    ImGuiWidgets::EndPropertyTable();
                }
                ImGui::PopStyleVar();

                if (drawInfo.drawTime.has_value())
                {
                    ImGuiWidgets::Graph("GPU##DrawTimeGraph", drawTimeSamples, { .oldestSampleIndex = currentSampleIndex, .sampleRate = SAMPLE_RATE, .unit = "ms", .color = DEVICE_COLOR });
                }
                EndSection();
            }
        }
        ImGui::End();
    }

}
