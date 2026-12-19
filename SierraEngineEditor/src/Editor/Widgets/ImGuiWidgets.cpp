//
// Created by Nikolay Kanchevski on 28.10.24.
//

#include "ImGuiWidgets.h"

#include <numeric>

namespace SierraEngine
{

    namespace
    {
        // Label colors of the property tables being drawn, innermost last, as tables can be nested within properties of others
        std::vector<std::optional<ImVec4>> propertyTableLabelColors = { };

        [[nodiscard]] ImVec4 WithAlpha(ImVec4 color, const f32 alpha)
        {
            color.w = alpha;
            return color;
        }

        struct FrameInfo
        {
            ImGuiCol color = ImGuiCol_FrameBg;
            ImGuiCol hoveredColor = ImGuiCol_FrameBgHovered;
            ImGuiCol activeColor = ImGuiCol_FrameBgActive;

            f32 width = 0.0f;
            ImDrawFlags drawFlags = ImDrawFlags_RoundCornersAll;
            f32 rounding = 0.0f;
        };

        // Draw item over a frame of its own, as frames ImGui draws can only have all of their corners rounded
        bool FramedItem(const FrameInfo& frameInfo, const std::function<bool()>& Item)
        {
            const ImU32 color = ImGui::GetColorU32(frameInfo.color);
            const ImU32 hoveredColor = ImGui::GetColorU32(frameInfo.hoveredColor);
            const ImU32 activeColor = ImGui::GetColorU32(frameInfo.activeColor);
            const ImU32 borderColor = ImGui::GetColorU32(ImGuiCol_Border);
            const f32 borderSize = ImGui::GetStyle().FrameBorderSize;

            // Frame depends on whether item is hovered or active, so it is drawn after item, into a channel beneath it
            ImDrawList* drawList = ImGui::GetWindowDrawList();
            drawList->ChannelsSplit(2);
            drawList->ChannelsSetCurrent(1);

            ImGui::PushStyleColor(frameInfo.color, IM_COL32_BLACK_TRANS);
            ImGui::PushStyleColor(frameInfo.hoveredColor, IM_COL32_BLACK_TRANS);
            ImGui::PushStyleColor(frameInfo.activeColor, IM_COL32_BLACK_TRANS);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
            const bool result = Item();
            ImGui::PopStyleVar();
            ImGui::PopStyleColor(3);

            // Leave out label, drawn to the right of frame
            const ImVec2 min = ImGui::GetItemRectMin();
            const ImVec2 max = { ImMin(ImGui::GetItemRectMax().x, min.x + frameInfo.width), ImGui::GetItemRectMax().y };

            drawList->ChannelsSetCurrent(0);
            drawList->AddRectFilled(min, max, ImGui::IsItemActive() ? activeColor : ImGui::IsItemHovered() ? hoveredColor : color, frameInfo.rounding, frameInfo.drawFlags);
            if (borderSize > 0.0f) drawList->AddRect(min, max, borderColor, frameInfo.rounding, frameInfo.drawFlags, borderSize);
            drawList->ChannelsMerge();

            return result;
        }

        [[nodiscard]] f32 DataTypeToFloat(const ImGuiDataType dataType, const void* value)
        {
            switch (dataType)
            {
                case ImGuiDataType_S8:      return static_cast<f32>(*static_cast<const i8*>(value));
                case ImGuiDataType_U8:      return static_cast<f32>(*static_cast<const u8*>(value));
                case ImGuiDataType_S16:     return static_cast<f32>(*static_cast<const i16*>(value));
                case ImGuiDataType_U16:     return static_cast<f32>(*static_cast<const u16*>(value));
                case ImGuiDataType_S32:     return static_cast<f32>(*static_cast<const i32*>(value));
                case ImGuiDataType_U32:     return static_cast<f32>(*static_cast<const u32*>(value));
                case ImGuiDataType_S64:     return static_cast<f32>(*static_cast<const i64*>(value));
                case ImGuiDataType_U64:     return static_cast<f32>(*static_cast<const u64*>(value));
                case ImGuiDataType_Float:   return *static_cast<const f32*>(value);
                case ImGuiDataType_Double:  return static_cast<f32>(*static_cast<const f64*>(value));
                default:                    break;
            }

            return 1.0f;
        }

        // Cut off start of text, rather than its end, so it keeps its ending (such as the name of a file at the end of a path)
        [[nodiscard]] std::string TruncateTextStart(const std::string_view text, const f32 maxWidth)
        {
            if (ImGui::CalcTextSize(text.data(), text.data() + text.size()).x <= maxWidth)
                return std::string(text);

            constexpr std::string_view ELLIPSIS = "...";
            const f32 ellipsisWidth = ImGui::CalcTextSize(ELLIPSIS.data(), ELLIPSIS.data() + ELLIPSIS.size()).x;

            size start = 0;
            while (start < text.size())
            {
                start++;

                // Step forward to the start of a UTF-8 character
                while (start < text.size() && (static_cast<u8>(text[start]) & 0xC0) == 0x80) start++;

                const f32 width = ImGui::CalcTextSize(text.data() + start, text.data() + text.size()).x + ellipsisWidth;
                if (width <= maxWidth) return std::string(ELLIPSIS) + std::string(text.substr(start));
            }

            return std::string(ELLIPSIS);
        }

        // Draw path as read-only text, followed by a button to browse for another, returning whether button was pressed
        bool FilePathInput(const std::string_view label, const Sierra::Path& value, const f32 width)
        {
            const ImGuiStyle& style = ImGui::GetStyle();
            ImGui::PushID(label.data(), label.data() + label.size());

            constexpr const char* BROWSE_BUTTON_LABEL = "Browse";
            f32 buttonWidth = ImGui::CalcTextSize(BROWSE_BUTTON_LABEL).x + 2.0f * style.FramePadding.x;
            const f32 pathWidth = width - (buttonWidth + style.ItemSpacing.x);

            // Without room for path, button takes up the whole width
            constexpr f32 MAX_BUTTON_WIDTH_OVER_PATH = 0.70f;
            if (buttonWidth > MAX_BUTTON_WIDTH_OVER_PATH * pathWidth)
            {
                buttonWidth = width;
            }
            else
            {
                // Show end of path, as it names the file, and the whole of it on hover
                const std::string path = value;
                std::string shownPath = TruncateTextStart(path, pathWidth - 2.0f * style.FramePadding.x);

                ImGui::SetNextItemWidth(pathWidth);
                ImGui::InputText("##Path", &shownPath, ImGuiInputTextFlags_ReadOnly);
                if (shownPath.size() != path.size() && ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip)) ImGui::SetTooltip("%s", path.c_str());

                ImGui::SameLine();
            }

            const bool pressed = ImGuiWidgets::Button(BROWSE_BUTTON_LABEL, { .width = buttonWidth });
            ImGui::PopID();
            return pressed;
        }
    }

    std::string ImGuiWidgets::TruncateText(const f32 fontSize, const std::string_view text, const f32 maxWidth, ImFont* font)
    {
        if (font == nullptr)
            return std::string(text);

        if (font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, text.data(), text.data() + text.size()).x <= maxWidth)
            return std::string(text);

        constexpr std::string_view ELLIPSIS = "...";
        const f32 ellipsisWidth = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, ELLIPSIS.data(), ELLIPSIS.data() + ELLIPSIS.size()).x;

        size end = text.size();
        while (end > 0)
        {
            end--;

            // Step back to the start of a UTF-8 character
            while (end > 0 && (static_cast<u8>(text[end]) & 0xC0) == 0x80) end--;

            const f32 width = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, text.data(), text.data() + end).x + ellipsisWidth;
            if (width <= maxWidth) return std::string(text.substr(0, end)) + std::string(ELLIPSIS);
        }

        return std::string(ELLIPSIS);
    }

    void ImGuiWidgets::HorizontalIndent(const f32 indent)
    {
        ImGui::Dummy({ indent, 0.0f });
    }

    void ImGuiWidgets::VerticalIndent(const f32 indent)
    {
        ImGui::Dummy({ 0.0f, indent });
    }

    void ImGuiWidgets::Indent(const f32x2 indent)
    {
        HorizontalIndent(indent.x);
        VerticalIndent(indent.y);
    }

    void ImGuiWidgets::BeginHorizontalPadding(const f32 padding)
    {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { padding, 0 });
        ImGui::BeginChild("##HorizontalPadding", { }, ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_AutoResizeY);
        ImGui::PopStyleVar();
    }

    void ImGuiWidgets::BeginVerticalPadding(const f32 padding)
    {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { 0, padding });
        ImGui::BeginChild("##VerticalPadding", { }, ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_AutoResizeY);
        ImGui::PopStyleVar();
    }

    void ImGuiWidgets::BeginPadding(const f32x2 padding)
    {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, padding);
        ImGui::BeginChild("##Padding", { }, ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_AutoResizeY);
        ImGui::PopStyleVar();
    }

    void ImGuiWidgets::EndPadding()
    {
        ImGui::EndChild();
    }

    bool ImGuiWidgets::BeginPropertyTable(const ImGuiPropertyTableInfo& tableInfo)
    {
        if (ImGui::BeginTable("PropertyTable", 2, tableInfo.tableFlags))
        {
            ImGui::TableSetupColumn("PropertyTableLabelColumn", tableInfo.labelColumnFlags, tableInfo.labelColumnWidth);
            ImGui::TableSetupColumn("PropertyTableValueColumn", tableInfo.valueColumnFlags);

            propertyTableLabelColors.push_back(tableInfo.labelColor);
            return true;
        }

        return false;
    }

    void ImGuiWidgets::BeginProperty(const std::string_view label, const std::string_view tooltip)
    {
        ImGui::PushID(label.data(), label.data() + label.size());

        ImGui::TableNextRow();
        ImGui::TableNextColumn();

        const std::optional<ImVec4> labelColor = !propertyTableLabelColors.empty() ? propertyTableLabelColors.back() : std::nullopt;
        if (labelColor.has_value()) ImGui::PushStyleColor(ImGuiCol_Text, *labelColor);
        ImGui::AlignTextToFramePadding();
        ImGui::TextEx(label.data(), label.data() + label.size());
        if (labelColor.has_value()) ImGui::PopStyleColor();

        if (!tooltip.empty() && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
        {
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, ImGui::GetStyle().FrameRounding * 1.5f);
            {
                ImGui::BeginTooltip();
                ImGui::TextUnformatted(tooltip.data(), tooltip.data() + tooltip.size());
                ImGui::EndTooltip();
            }
            ImGui::PopStyleVar();
        }

        ImGui::TableNextColumn();
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
    }

    void ImGuiWidgets::EndProperty()
    {
        ImGui::PopID();
    }

    void ImGuiWidgets::EndPropertyTable()
    {
        propertyTableLabelColors.pop_back();
        ImGui::EndTable();
    }

    bool ImGuiWidgets::TextInput(const char* const label, std::string& value, const ImGuiTextInputInfo& inputInfo)
    {
        ImGui::SetNextItemWidth(inputInfo.width);
        return ImGui::InputText(label, &value, inputInfo.flags, inputInfo.CharacterCallback, inputInfo.userData);
    }

    bool ImGuiWidgets::FileSelectInput(const std::string_view label, Sierra::Path& value, const Sierra::PlatformContext& platformContext, const ImGuiFileSelectInputInfo& inputInfo)
    {
        if (!FilePathInput(label, value, inputInfo.width))
            return false;

        std::vector<Sierra::Path> filePaths = platformContext.OpenPathSelectionDialog({
            .message = inputInfo.message,
            .buttonText = !inputInfo.buttonText.empty() ? inputInfo.buttonText : "Open",
            .directoryPath = inputInfo.directoryPath,
            .allowDirectories = inputInfo.allowDirectories,
            .allowFiles = inputInfo.allowFiles,
            .allowedFileExtensions = inputInfo.allowedFileExtensions
        });

        if (filePaths.empty())
        {
            return false;
        }

        value = std::move(filePaths.front());
        return true;
    }

    bool ImGuiWidgets::FileSaveInput(const std::string_view label, Sierra::Path& value, const Sierra::PlatformContext& platformContext, const ImGuiFileSaveInputInfo& inputInfo)
    {
        if (!FilePathInput(label, value, inputInfo.width))
        {
            return false;
        }

        const std::optional<Sierra::Path> filePath = platformContext.OpenPathSaveDialog({
            .message = inputInfo.message,
            .buttonText = inputInfo.buttonText,
            .directoryPath = inputInfo.directoryPath,
            .pathName = inputInfo.fileName,
            .allowedFileExtensions = inputInfo.allowedFileExtensions
        });

        if (!filePath.has_value())
        {
            return false;
        }

        value = std::move(*filePath);
        return true;
    }

    bool ImGuiWidgets::NumericInput(const char* const label, void* value, const ImGuiDataType dataType, const ImGuiNumericInputInfo& inputInfo)
    {
        const f32 speed = inputInfo.step != nullptr ? DataTypeToFloat(dataType, inputInfo.step) : 1.0f;

        return FramedItem({ .width = inputInfo.width, .drawFlags = inputInfo.drawFlags, .rounding = inputInfo.rounding }, [&]() -> bool
        {
            ImGui::SetNextItemWidth(inputInfo.width);
            return ImGui::DragScalar(label, dataType, value, speed, inputInfo.min, inputInfo.max, inputInfo.format, inputInfo.dragFlags);
        });
    }

    bool ImGuiWidgets::NumericEnterInput(const char* const label, void* value, const ImGuiDataType dataType, const ImGuiNumericInputInfo& inputInfo)
    {
        const bool result = ImGui::InputScalar(label, dataType, value, inputInfo.step, nullptr, inputInfo.format, inputInfo.enterFlags);
        ImGui::DataTypeClamp(dataType, value, inputInfo.min, inputInfo.max);
        return result;
    }

    bool ImGuiWidgets::VectorInput(const std::string_view label, void* value, const size length, const ImGuiDataType dataType, const ImGuiVectorInputInfo& inputInfo)
    {
        ImGui::PushID(label.data(), label.data() + label.size());
        const f32 buttonWidth = ImGui::GetFrameHeight();

        ImDrawFlags inputFieldRounding = ImDrawFlags_RoundCornersRight;
        f32 inputFieldWidth = (inputInfo.width - static_cast<f32>(length - 1) * ImGui::GetStyle().ItemSpacing.x) / static_cast<f32>(length) - buttonWidth;

        bool drawButtons = true;
        bool splitIntoRows = false;

        constexpr f32 MAX_BUTTON_WIDTH_OVER_INPUT_FIELD = 0.7f;
        if (buttonWidth > MAX_BUTTON_WIDTH_OVER_INPUT_FIELD * inputFieldWidth)
        {
            if (length != 2 && length % 2 == 0)
            {
                splitIntoRows = true;
                inputFieldWidth += ImGui::GetStyle().ItemSpacing.x + inputFieldWidth + buttonWidth;

                if (buttonWidth > MAX_BUTTON_WIDTH_OVER_INPUT_FIELD * inputFieldWidth)
                {
                    drawButtons = false;
                }
            }
            else
            {
                drawButtons = false;
            }
        }

        const char* format = nullptr;
        if (dataType == ImGuiDataType_Float || dataType == ImGuiDataType_Double)
        {
            const f32 characterWidth = ImGui::CalcTextSize("0").x;
            format = (characterWidth < inputFieldWidth / 7.0f) ? "%.2f" : "%.1f";
        }

        if (!drawButtons)
        {
            inputFieldWidth += buttonWidth;
            inputFieldRounding = ImDrawFlags_RoundCornersAll;
        }

        bool modified = false;
        const size dataTypeSize = ImGui::DataTypeGetInfo(dataType)->Size;
        for (size i = 0; i < length; i++)
        {
            constexpr std::array<char, 4> SYMBOLS = { 'X', 'Y', 'Z', 'W' };
            if (drawButtons)
            {
                ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, { 0.0f, ImGui::GetStyle().ItemSpacing.y / 2.0f });

                constexpr std::array BUTTON_COLORS
                {
                    ImVec4 { 0.80f, 0.10f, 0.15f, 1.00f },
                    ImVec4 { 0.20f, 0.70f, 0.20f, 1.00f },
                    ImVec4 { 0.10f, 0.25f, 0.80f, 1.00f },
                    ImVec4 { 0.60f, 0.07f, 0.60f, 1.00f }
                };

                ImGui::PushStyleColor(ImGuiCol_Button, BUTTON_COLORS[i]);
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, BUTTON_COLORS[i] + ImVec4(0.1f, 0.1f, 0.1f, 0.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, BUTTON_COLORS[i]);

                const char symbol[2] = { SYMBOLS[i % SYMBOLS.size()], '\0' };
                if (Button(symbol, { .width = buttonWidth, .drawFlags = ImDrawFlags_RoundCornersLeft }))
                {
                    std::memcpy(reinterpret_cast<u8*>(value) + (i * dataTypeSize), reinterpret_cast<const u8*>(inputInfo.resetValues) + (i * dataTypeSize), dataTypeSize);
                    modified = true;
                }

                ImGui::PopStyleColor(3);
                ImGui::SameLine();
            }

            const ImGuiNumericInputInfo numericInputInfo
            {
                .step = inputInfo.step,
                .min = inputInfo.min,
                .max = inputInfo.max,
                .format = format,
                .dragFlags = inputInfo.flags,
                .width = inputFieldWidth,
                .drawFlags = inputFieldRounding,
            };

            ImGui::SetNextItemWidth(inputFieldWidth);
            const char ID[4] = { '#', '#', SYMBOLS[i], '\0' };
            if (NumericInput(ID, reinterpret_cast<u8*>(value) + (i * dataTypeSize), dataType, numericInputInfo))
            {
                modified = true;
            }

            if (drawButtons)
            {
                ImGui::PopStyleVar();
            }

            if (i % 2 == 0 || !splitIntoRows)
            {
                ImGui::SameLine();
            }
        }

        ImGui::PopID();
        return modified;
    }

    bool ImGuiWidgets::ColorInput(const char* const label, f32x3& value, const ImGuiColorInputInfo& inputInfo)
    {
        return ImGui::ColorEdit3(label, &value[0], inputInfo.flags);
    }

    bool ImGuiWidgets::ColorInput(const char* const label, f32x4& value, const ImGuiColorInputInfo& inputInfo)
    {
        return ImGui::ColorEdit4(label, &value[0], inputInfo.flags);
    }

    bool ImGuiWidgets::ImageInput(const std::string_view, Sierra::Path& value, const Sierra::PlatformContext& platformContext, const ImGuiImageInputInfo& inputInfo)
    {
        const ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (!window || window->SkipItems) return false;

        const f32 size = inputInfo.width;
        const auto backgroundRect = ImRect(window->DC.CursorPos, window->DC.CursorPos + ImVec2(size, size));
        ImGui::ItemSize(backgroundRect);

        const ImGuiStyle& style = ImGui::GetStyle();
        window->DrawList->AddRectFilled(backgroundRect.Min, backgroundRect.Max, ImGui::GetColorU32(ImGuiCol_FrameBg), style.FrameRounding);
        ImGui::RenderFrameBorder(backgroundRect.Min, backgroundRect.Max, style.FrameRounding);

        if (inputInfo.previewID.has_value())
        {
            const f32 scaling = glm::min(
                size / static_cast<f32>(inputInfo.imageWidth),
                size / static_cast<f32>(inputInfo.imageHeight)
            );

            ImRect imageRect = { };
            constexpr f32 PADDING = 2.0f;
            switch (inputInfo.fitType)
            {
                case ImGuiImageInputFitType::Fit:
                {
                    const f32 width = static_cast<f32>(inputInfo.imageWidth) * scaling;
                    const f32 height = static_cast<f32>(inputInfo.imageHeight) * scaling;

                    const f32 widthPadding = (size - width) / 2.0f + PADDING;
                    const f32 heightPadding = (size - height) / 2.0f + PADDING;
                    imageRect = ImRect(ImVec2(backgroundRect.Min.x + widthPadding, backgroundRect.Min.y + heightPadding), ImVec2(backgroundRect.Max.x - widthPadding, backgroundRect.Max.y - heightPadding));

                    break;
                }
                case ImGuiImageInputFitType::Stretch:
                {
                    ImRect(ImVec2(backgroundRect.Min.x + PADDING, backgroundRect.Min.y + PADDING), ImVec2(backgroundRect.Max.x - PADDING, backgroundRect.Max.y - PADDING));
                    break;
                }
            }

            window->DrawList->AddImage(ImTextureRef(inputInfo.previewID->GetValue()), imageRect.Min, imageRect.Max);
        }

        constexpr const char* BROWSE_BUTTON_LABEL = "Browse";
        const f32 browseButtonWidth = ImGui::CalcTextSize(BROWSE_BUTTON_LABEL).x + 2 * style.FramePadding.x;

        BeginHorizontalPadding((size - browseButtonWidth) / 2.0f);

        const ImGuiFileSelectInputInfo filePathInputInfo
        {
            .directoryPath = inputInfo.directoryPath,
            .allowedFileExtensions = inputInfo.allowedFileExtensions,
            .width = browseButtonWidth
        };
        const bool result = FileSelectInput("##ImageInputFileSelectInput", value, platformContext, filePathInputInfo);

        EndPadding();
        return result;
    }

    bool ImGuiWidgets::Button(const char* const label, const ImGuiButtonInfo& buttonInfo)
    {
        const FrameInfo frameInfo
        {
            .color = ImGuiCol_Button,
            .hoveredColor = ImGuiCol_ButtonHovered,
            .activeColor = ImGuiCol_ButtonActive,
            .width = buttonInfo.width,
            .drawFlags = buttonInfo.drawFlags,
            .rounding = buttonInfo.rounding
        };

        return FramedItem(frameInfo, [&]() -> bool { return ImGui::ButtonEx(label, { buttonInfo.width, 0.0f }, buttonInfo.flags); });
    }

    bool ImGuiWidgets::Dropdown(const char* const label, u32& value, const ImGuiDropdownInfo& dropdownInfo)
    {
        bool modified = false;

        // Preview is left empty, so selected option can be drawn centered instead
        ImGui::SetNextItemWidth(dropdownInfo.width);
        if (ImGui::BeginCombo(label, "", dropdownInfo.flags))
        {
            for (u32 i = 0; i < dropdownInfo.options.size(); i++)
            {
                const ImGuiDropdownOption& option = dropdownInfo.options[i];
                const bool selected = value == i;

                ImGui::BeginDisabled(option.disabled);
                if (ImGui::Selectable(option.text, selected) && !selected)
                {
                    value = i;
                    modified = true;
                }
                if (selected) ImGui::SetItemDefaultFocus();
                ImGui::EndDisabled();
            }

            ImGui::EndCombo();
        }

        // Center selected option left of the arrow, where preview is clipped to
        if (value < dropdownInfo.options.size() && ImGui::BeginComboPreview())
        {
            const std::string_view text = dropdownInfo.options[value].text;
            const f32 textWidth = ImGui::CalcTextSize(text.data(), text.data() + text.size()).x;

            const f32 padding = ImGui::GetStyle().FramePadding.x;
            const f32 previewWidth = dropdownInfo.width - ((dropdownInfo.flags & ImGuiComboFlags_NoArrowButton) ? 0.0f : ImGui::GetFrameHeight());
            const ImVec2 cursor = ImGui::GetCursorScreenPos();
            ImGui::SetCursorScreenPos({ cursor.x - padding + ImMax(padding, (previewWidth - textWidth) * 0.5f), cursor.y });
            ImGui::TextUnformatted(text.data(), text.data() + text.size());

            ImGui::EndComboPreview();
        }

        return modified;
    }

    void ImGuiWidgets::Badge(const std::string_view text, const ImGuiBadgeInfo& badgeInfo)
    {
        const ImGuiStyle& style = ImGui::GetStyle();
        const ImVec2 textSize = ImGui::CalcTextSize(text.data(), text.data() + text.size());

        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max = { min.x + textSize.x + style.FramePadding.x * 2.0f, min.y + ImGui::GetFrameHeight() };
        const f32 rounding = (max.y - min.y) * 0.5f;

        ImDrawList* const drawList = ImGui::GetWindowDrawList();
        drawList->AddRectFilled(min, max, ImGui::GetColorU32(WithAlpha(badgeInfo.color, badgeInfo.color.w * 0.16f)), rounding);
        drawList->AddRect(min, max, ImGui::GetColorU32(WithAlpha(badgeInfo.color, badgeInfo.color.w * 0.55f)), rounding);
        drawList->AddText({ min.x + style.FramePadding.x, min.y + style.FramePadding.y }, ImGui::GetColorU32(badgeInfo.color), text.data(), text.data() + text.size());

        ImGui::Dummy({ max.x - min.x, max.y - min.y });
    }

    void ImGuiWidgets::ProgressBar(const f32 fraction, const ImGuiProgressBarInfo& progressBarInfo)
    {
        const std::string overlay = std::string(progressBarInfo.overlay);

        ImGui::PushStyleColor(ImGuiCol_PlotHistogram, progressBarInfo.color);
        ImGui::ProgressBar(glm::clamp(fraction, 0.0f, 1.0f), { progressBarInfo.width, 0.0f }, !overlay.empty() ? overlay.c_str() : nullptr);
        ImGui::PopStyleColor();
    }

    void ImGuiWidgets::Graph(const std::string_view label, const std::span<const f32> samples, const ImGuiGraphInfo& graphInfo)
    {
        const size sampleCount = samples.size();
        if (sampleCount < 2) return;

        const ImGuiStyle& style = ImGui::GetStyle();
        const ImGuiID ID = ImGui::GetID(label.data(), label.data() + label.size());
        const std::string unitSuffix = !graphInfo.unit.empty() ? SR_FORMAT(" {0}", graphInfo.unit) : std::string();

        const f32 highestSample = *std::ranges::max_element(samples);
        const f32 average = std::accumulate(samples.begin(), samples.end(), 0.0f) / static_cast<f32>(sampleCount);

        // Ease the vertical scale towards the highest sample, so the graph does not jump whenever a spike enters or leaves it (but never let a sample go past the top), keeping it between frames in the window's storage
        f32 scale = 0.0f;
        {
            ImGuiStorage& storage = *ImGui::GetStateStorage();
            const ImGuiID scaleID = ImHashStr("Scale", 0, ID);

            const f32 targetScale = glm::max(highestSample * 1.25f, 1e-6f);
            scale = storage.GetFloat(scaleID, 0.0f);
            scale = scale <= 0.0f ? targetScale : glm::mix(scale, targetScale, glm::clamp(ImGui::GetIO().DeltaTime * 3.0f, 0.0f, 1.0f));
            scale = glm::max(scale, highestSample * 1.05f);
            storage.SetFloat(scaleID, scale);
        }

        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max = { min.x + graphInfo.width, min.y + graphInfo.height };
        const ImRect boundingBox = { min, max };
        ImGui::ItemSize(boundingBox);
        if (!ImGui::ItemAdd(boundingBox, ID)) return;
        const bool hovered = ImGui::IsItemHovered();

        ImDrawList* const drawList = ImGui::GetWindowDrawList();
        drawList->AddRectFilled(min, max, ImGui::GetColorU32(ImGuiCol_FrameBg), style.FrameRounding);
        drawList->AddRect(min, max, ImGui::GetColorU32(ImGuiCol_Border), style.FrameRounding);

        // Title (the label up to any "##") on the left, and peak on the right, above the plot
        const f32 textTop = min.y + style.FramePadding.y;
        const char* const titleEnd = ImGui::FindRenderedTextEnd(label.data(), label.data() + label.size());
        drawList->AddText({ min.x + style.FramePadding.x, textTop }, ImGui::GetColorU32(graphInfo.color), label.data(), titleEnd);

        const std::string peakText = SR_FORMAT("peak {0:.2f}{1}", highestSample, unitSuffix);
        const f32 peakWidth = ImGui::CalcTextSize(peakText.c_str()).x;
        drawList->AddText({ max.x - style.FramePadding.x - peakWidth, textTop }, ImGui::GetColorU32(ImGuiCol_TextDisabled), peakText.c_str());

        const ImVec2 plotMin = { min.x + style.FrameRounding, textTop + ImGui::GetTextLineHeight() + style.FramePadding.y };
        const ImVec2 plotMax = { max.x - style.FrameRounding, max.y - style.FramePadding.y };
        const f32 plotHeight = plotMax.y - plotMin.y;

        std::vector<ImVec2> points(sampleCount);
        for (size i = 0; i < sampleCount; i++)
        {
            const f32 value = samples[(graphInfo.oldestSampleIndex + i) % sampleCount];
            const f32 x = plotMin.x + (plotMax.x - plotMin.x) * static_cast<f32>(i) / static_cast<f32>(sampleCount - 1);
            points[i] = { x, plotMax.y - glm::clamp(value / scale, 0.0f, 1.0f) * plotHeight };
        }

        // Fill under the line with a vertical gradient, fading out towards the bottom (two vertices per sample, joined into a strip of quads)
        // NOTE: Opacity follows height within the whole plot, rather than within each column, as only then do both triangles of a quad blend alike, leaving no seams between them
        {
            const f32 fillAlpha = graphInfo.color.w * 0.45f;
            const ImVec2 whitePixel = ImGui::GetFontTexUvWhitePixel();
            const ImU32 bottomColor = ImGui::GetColorU32(WithAlpha(graphInfo.color, 0.0f));

            drawList->PrimReserve(static_cast<int>((sampleCount - 1) * 6), static_cast<int>(sampleCount * 2));
            const u32 baseIndex = drawList->_VtxCurrentIdx;
            for (const ImVec2 point : points)
            {
                const f32 height = (plotMax.y - point.y) / plotHeight;
                drawList->PrimWriteVtx(point, whitePixel, ImGui::GetColorU32(WithAlpha(graphInfo.color, fillAlpha * height)));
                drawList->PrimWriteVtx({ point.x, plotMax.y }, whitePixel, bottomColor);
            }
            for (u32 i = 0; i + 1 < static_cast<u32>(sampleCount); i++)
            {
                const u32 top = baseIndex + i * 2;
                drawList->PrimWriteIdx(static_cast<ImDrawIdx>(top));
                drawList->PrimWriteIdx(static_cast<ImDrawIdx>(top + 1));
                drawList->PrimWriteIdx(static_cast<ImDrawIdx>(top + 3));
                drawList->PrimWriteIdx(static_cast<ImDrawIdx>(top));
                drawList->PrimWriteIdx(static_cast<ImDrawIdx>(top + 3));
                drawList->PrimWriteIdx(static_cast<ImDrawIdx>(top + 2));
            }
        }

        // Dashed average line
        {
            constexpr f32 DASH_LENGTH = 4.0f;
            const f32 averageY = plotMax.y - glm::clamp(average / scale, 0.0f, 1.0f) * plotHeight;
            const ImU32 averageColor = ImGui::GetColorU32(WithAlpha(graphInfo.color, graphInfo.color.w * 0.45f));
            for (f32 x = plotMin.x; x < plotMax.x; x += DASH_LENGTH * 2.0f)
            {
                drawList->AddLine({ x, averageY }, { glm::min(x + DASH_LENGTH, plotMax.x), averageY }, averageColor);
            }
        }

        drawList->AddPolyline(points.data(), static_cast<int>(sampleCount), ImGui::GetColorU32(graphInfo.color), ImDrawFlags_None, 1.5f);

        // Mark the hovered sample, and tell its value (and age, if known)
        if (hovered)
        {
            const f32 hoveredFraction = glm::clamp((ImGui::GetIO().MousePos.x - plotMin.x) / (plotMax.x - plotMin.x), 0.0f, 1.0f);
            const size hoveredIndex = static_cast<size>(std::lround(hoveredFraction * static_cast<f32>(sampleCount - 1)));
            const ImVec2 point = points[hoveredIndex];

            drawList->AddLine({ point.x, plotMin.y }, { point.x, plotMax.y }, ImGui::GetColorU32(ImGuiCol_Text, 0.20f));
            drawList->AddCircleFilled(point, 3.5f, ImGui::GetColorU32(graphInfo.color));

            const f32 value = samples[(graphInfo.oldestSampleIndex + hoveredIndex) % sampleCount];
            std::string tooltip = SR_FORMAT("{0:.3f}{1}", value, unitSuffix);
            if (graphInfo.sampleRate > 0.0) tooltip += SR_FORMAT("\n{0:.2f} s ago", static_cast<f64>(sampleCount - 1 - hoveredIndex) / graphInfo.sampleRate);
            ImGui::SetTooltip("%s", tooltip.c_str());
        }
    }

}
