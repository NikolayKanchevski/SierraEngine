//
// Created by Nikolay Kanchevski on 28.10.24.
//

#include "ImGuiWidgets.h"

namespace SierraEngine
{

    namespace
    {
        struct FrameInfo
        {
            ImGuiCol color = ImGuiCol_FrameBg;
            ImGuiCol hoveredColor = ImGuiCol_FrameBgHovered;
            ImGuiCol activeColor = ImGuiCol_FrameBgActive;

            float32 width = 0.0f;
            ImDrawFlags drawFlags = ImDrawFlags_RoundCornersAll;
            float32 rounding = 0.0f;
        };

        // Draw item over a frame of its own, as frames ImGui draws can only have all of their corners rounded
        bool FramedItem(const FrameInfo& frameInfo, const std::function<bool()>& Item)
        {
            const ImU32 color = ImGui::GetColorU32(frameInfo.color);
            const ImU32 hoveredColor = ImGui::GetColorU32(frameInfo.hoveredColor);
            const ImU32 activeColor = ImGui::GetColorU32(frameInfo.activeColor);
            const ImU32 borderColor = ImGui::GetColorU32(ImGuiCol_Border);
            const float32 borderSize = ImGui::GetStyle().FrameBorderSize;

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

        [[nodiscard]] float32 DataTypeToFloat(const ImGuiDataType dataType, const void* value)
        {
            switch (dataType)
            {
                case ImGuiDataType_S8:      return static_cast<float32>(*static_cast<const int8*>(value));
                case ImGuiDataType_U8:      return static_cast<float32>(*static_cast<const uint8*>(value));
                case ImGuiDataType_S16:     return static_cast<float32>(*static_cast<const int16*>(value));
                case ImGuiDataType_U16:     return static_cast<float32>(*static_cast<const uint16*>(value));
                case ImGuiDataType_S32:     return static_cast<float32>(*static_cast<const int32*>(value));
                case ImGuiDataType_U32:     return static_cast<float32>(*static_cast<const uint32*>(value));
                case ImGuiDataType_S64:     return static_cast<float32>(*static_cast<const int64*>(value));
                case ImGuiDataType_U64:     return static_cast<float32>(*static_cast<const uint64*>(value));
                case ImGuiDataType_Float:   return *static_cast<const float32*>(value);
                case ImGuiDataType_Double:  return static_cast<float32>(*static_cast<const float64*>(value));
                default:                    break;
            }

            return 1.0f;
        }

        // Cut off start of text, rather than its end, so it keeps its ending (such as the name of a file at the end of a path)
        [[nodiscard]] std::string TruncateTextStart(const std::string_view text, const float32 maxWidth)
        {
            if (ImGui::CalcTextSize(text.data(), text.data() + text.size()).x <= maxWidth)
                return std::string(text);

            constexpr std::string_view ELLIPSIS = "...";
            const float32 ellipsisWidth = ImGui::CalcTextSize(ELLIPSIS.data(), ELLIPSIS.data() + ELLIPSIS.size()).x;

            size start = 0;
            while (start < text.size())
            {
                start++;

                // Step forward to the start of a UTF-8 character
                while (start < text.size() && (static_cast<uint8>(text[start]) & 0xC0) == 0x80) start++;

                const float32 width = ImGui::CalcTextSize(text.data() + start, text.data() + text.size()).x + ellipsisWidth;
                if (width <= maxWidth) return std::string(ELLIPSIS) + std::string(text.substr(start));
            }

            return std::string(ELLIPSIS);
        }

        // Draw path as read-only text, followed by a button to browse for another, returning whether button was pressed
        bool FilePathInput(const std::string_view label, const Sierra::Path& value, const float32 width)
        {
            const ImGuiStyle& style = ImGui::GetStyle();
            ImGui::PushID(label.data(), label.data() + label.size());

            constexpr std::string_view BROWSE_BUTTON_LABEL = "Browse";
            float32 buttonWidth = ImGui::CalcTextSize(BROWSE_BUTTON_LABEL.data(), BROWSE_BUTTON_LABEL.data() + BROWSE_BUTTON_LABEL.size()).x + 2.0f * style.FramePadding.x;
            const float32 pathWidth = width - (buttonWidth + style.ItemSpacing.x);

            // Without room for path, button takes up the whole width
            constexpr float32 MAX_BUTTON_WIDTH_OVER_PATH = 0.70f;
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

    std::string ImGuiWidgets::TruncateText(const float32 fontSize, const std::string_view text, const float32 maxWidth, ImFont* font)
    {
        if (font == nullptr)
            return std::string(text);

        if (font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, text.data(), text.data() + text.size()).x <= maxWidth)
            return std::string(text);

        constexpr std::string_view ELLIPSIS = "...";
        const float32 ellipsisWidth = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, ELLIPSIS.data(), ELLIPSIS.data() + ELLIPSIS.size()).x;

        size end = text.size();
        while (end > 0)
        {
            end--;

            // Step back to the start of a UTF-8 character
            while (end > 0 && (static_cast<uint8>(text[end]) & 0xC0) == 0x80) end--;

            const float32 width = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, text.data(), text.data() + end).x + ellipsisWidth;
            if (width <= maxWidth) return std::string(text.substr(0, end)) + std::string(ELLIPSIS);
        }

        return std::string(ELLIPSIS);
    }

    void ImGuiWidgets::HorizontalIndent(const float32 indent)
    {
        ImGui::Dummy({ indent, 0.0f });
    }

    void ImGuiWidgets::VerticalIndent(const float32 indent)
    {
        ImGui::Dummy({ 0.0f, indent });
    }

    void ImGuiWidgets::Indent(const Vector2 indent)
    {
        HorizontalIndent(indent.x);
        VerticalIndent(indent.y);
    }

    void ImGuiWidgets::BeginHorizontalPadding(const float32 padding)
    {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { padding, 0 });
        ImGui::BeginChild("##HorizontalPadding", { }, ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_AutoResizeY);
        ImGui::PopStyleVar();
    }

    void ImGuiWidgets::BeginVerticalPadding(const float32 padding)
    {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { 0, padding });
        ImGui::BeginChild("##VerticalPadding", { }, ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_AutoResizeY);
        ImGui::PopStyleVar();
    }

    void ImGuiWidgets::BeginPadding(const Vector2 padding)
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
            ImGui::TableSetupColumn("PropertyTableLabelColumn", tableInfo.labelColumnFlags);
            ImGui::TableSetupColumn("PropertyTableValueColumn", tableInfo.valueColumnFlags);

            return true;
        }

        return false;
    }

    void ImGuiWidgets::BeginProperty(const std::string_view label, const std::string_view tooltip)
    {
        ImGui::PushID(label.data(), label.data() + label.size());

        ImGui::TableNextRow();
        ImGui::TableNextColumn();

        ImGui::AlignTextToFramePadding();
        ImGui::TextEx(label.data(), label.data() + label.size());

        if (!tooltip.empty() && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
        {
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, ImGui::GetStyle().FrameRounding * 1.5f);
            {
                ImGui::BeginTooltip();
                ImGui::TextUnformatted(tooltip.data());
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
        ImGui::EndTable();
    }

    bool ImGuiWidgets::TextInput(const std::string_view label, std::string& value, const ImGuiTextInputInfo& inputInfo)
    {
        ImGui::SetNextItemWidth(inputInfo.width);
        return ImGui::InputText(label.data(), &value, inputInfo.flags, inputInfo.CharacterCallback, inputInfo.userData);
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

        value = std::move(filePath.value());
        return true;
    }

    bool ImGuiWidgets::NumericInput(const std::string_view label, void* value, const ImGuiDataType dataType, const ImGuiNumericInputInfo& inputInfo)
    {
        const float32 speed = inputInfo.step != nullptr ? DataTypeToFloat(dataType, inputInfo.step) : 1.0f;
        const char* format = !inputInfo.format.empty() ? inputInfo.format.data() : nullptr;

        return FramedItem({ .width = inputInfo.width, .drawFlags = inputInfo.drawFlags, .rounding = inputInfo.rounding }, [&]() -> bool
        {
            ImGui::SetNextItemWidth(inputInfo.width);
            return ImGui::DragScalar(label.data(), dataType, value, speed, inputInfo.min, inputInfo.max, format, inputInfo.dragFlags);
        });
    }

    bool ImGuiWidgets::NumericEnterInput(const std::string_view label, void* value, const ImGuiDataType dataType, const ImGuiNumericInputInfo& inputInfo)
    {
        const bool result = ImGui::InputScalar(label.data(), dataType, value, inputInfo.step, nullptr, inputInfo.format.data(), inputInfo.enterFlags);
        ImGui::DataTypeClamp(dataType, value, inputInfo.min, inputInfo.max);
        return result;
    }

    bool ImGuiWidgets::VectorInput(const std::string_view label, void* value, const size length, const ImGuiDataType dataType, const ImGuiVectorInputInfo& inputInfo)
    {
        ImGui::PushID(label.data(), label.data() + label.size());
        const float32 buttonWidth = ImGui::GetFrameHeight();

        ImDrawFlags inputFieldRounding = ImDrawFlags_RoundCornersRight;
        float32 inputFieldWidth = (inputInfo.width - static_cast<float32>(length - 1) * ImGui::GetStyle().ItemSpacing.x) / static_cast<float32>(length) - buttonWidth;

        bool drawButtons = true;
        bool splitIntoRows = false;

        constexpr float32 MAX_BUTTON_WIDTH_OVER_INPUT_FIELD = 0.7f;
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

        std::string_view format = { };
        if (dataType == ImGuiDataType_Float || dataType == ImGuiDataType_Double)
        {
            const float32 characterWidth = ImGui::CalcTextSize("0").x;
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

                constexpr std::array<ImVec4, 4> BUTTON_COLORS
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
                if (Button(std::string_view(symbol, 1), { .width = buttonWidth, .drawFlags = ImDrawFlags_RoundCornersLeft }))
                {
                    std::memcpy(reinterpret_cast<uint8*>(value) + (i * dataTypeSize), reinterpret_cast<const uint8*>(inputInfo.resetValues) + (i * dataTypeSize), dataTypeSize);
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
            if (NumericInput(ID, reinterpret_cast<uint8*>(value) + (i * dataTypeSize), dataType, numericInputInfo))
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

    bool ImGuiWidgets::ColorInput(const std::string_view label, ColorRGB<float32>& value, const ImGuiColorInputInfo& inputInfo)
    {
        return ImGui::ColorEdit3(label.data(), &value[0], inputInfo.flags);
    }

    bool ImGuiWidgets::ColorInput(const std::string_view label, ColorRGBA<float32>& value, const ImGuiColorInputInfo& inputInfo)
    {
        return ImGui::ColorEdit4(label.data(), &value[0], inputInfo.flags);
    }

    bool ImGuiWidgets::ImageInput(const std::string_view label, Sierra::Path& value, const Sierra::PlatformContext& platformContext, const ImGuiImageInputInfo& inputInfo)
    {
        const ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (!window || window->SkipItems) return false;

        const float32 size = inputInfo.width;
        const ImRect backgroundRect = ImRect(window->DC.CursorPos, window->DC.CursorPos + ImVec2(size, size));
        ImGui::ItemSize(backgroundRect);

        const ImGuiStyle& style = ImGui::GetStyle();
        window->DrawList->AddRectFilled(backgroundRect.Min, backgroundRect.Max, ImGui::GetColorU32(ImGuiCol_FrameBg), style.FrameRounding);
        ImGui::RenderFrameBorder(backgroundRect.Min, backgroundRect.Max, style.FrameRounding);

        if (inputInfo.previewID.has_value())
        {
            const float32 scaling = glm::min(
                size / static_cast<float32>(inputInfo.imageWidth),
                size / static_cast<float32>(inputInfo.imageHeight)
            );

            ImRect imageRect = { };
            constexpr float32 PADDING = 2.0f;
            switch (inputInfo.fitType)
            {
                case ImGuiImageInputFitType::Fit:
                {
                    const float32 width = static_cast<float32>(inputInfo.imageWidth) * scaling;
                    const float32 height = static_cast<float32>(inputInfo.imageHeight) * scaling;

                    const float32 widthPadding = (size - width) / 2.0f + PADDING;
                    const float32 heightPadding = (size - height) / 2.0f + PADDING;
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

        constexpr std::string_view BROWSE_BUTTON_LABEL = "Browse";
        const float32 browseButtonWidth = ImGui::CalcTextSize(BROWSE_BUTTON_LABEL.data(), BROWSE_BUTTON_LABEL.data() + BROWSE_BUTTON_LABEL.size()).x + 2 * style.FramePadding.x;

        ImGuiWidgets::BeginHorizontalPadding((size - browseButtonWidth) / 2.0f);

        const ImGuiFileSelectInputInfo filePathInputInfo
        {
            .directoryPath = inputInfo.directoryPath,
            .allowedFileExtensions = inputInfo.allowedFileExtensions,
            .width = browseButtonWidth
        };
        const bool result = ImGuiWidgets::FileSelectInput("##ImageInputFileSelectInput", value, platformContext, filePathInputInfo);

        ImGuiWidgets::EndPadding();
        return result;
    }

    bool ImGuiWidgets::Button(const std::string_view label, const ImGuiButtonInfo& buttonInfo)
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

        return FramedItem(frameInfo, [&]() -> bool { return ImGui::ButtonEx(label.data(), { buttonInfo.width, 0.0f }, buttonInfo.flags); });
    }

    bool ImGuiWidgets::Dropdown(const std::string_view label, uint32& value, const ImGuiDropdownInfo& dropdownInfo)
    {
        bool modified = false;

        // Preview is left empty, so selected option can be drawn centered instead
        ImGui::SetNextItemWidth(dropdownInfo.width);
        if (ImGui::BeginCombo(label.data(), "", dropdownInfo.flags))
        {
            for (uint32 i = 0; i < dropdownInfo.options.size(); i++)
            {
                const ImGuiDropdownOption& option = dropdownInfo.options[i];
                const bool selected = value == i;

                ImGui::BeginDisabled(option.disabled);
                if (ImGui::Selectable(option.text.data(), selected) && !selected)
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
            const float32 textWidth = ImGui::CalcTextSize(text.data(), text.data() + text.size()).x;

            const float32 padding = ImGui::GetStyle().FramePadding.x;
            const float32 previewWidth = dropdownInfo.width - ((dropdownInfo.flags & ImGuiComboFlags_NoArrowButton) ? 0.0f : ImGui::GetFrameHeight());
            const ImVec2 cursor = ImGui::GetCursorScreenPos();
            ImGui::SetCursorScreenPos({ cursor.x - padding + ImMax(padding, (previewWidth - textWidth) * 0.5f), cursor.y });
            ImGui::TextUnformatted(text.data(), text.data() + text.size());

            ImGui::EndComboPreview();
        }

        return modified;
    }

}
