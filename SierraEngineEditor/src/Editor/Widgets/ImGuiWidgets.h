//
// Created by Nikolay Kanchevski on 28.10.24.
//

#pragma once

#include <Sierra/src/Platform/PlatformContext.h>
#include <Sierra/Sierra.slang>

namespace SierraEngine
{

    struct ImGuiPropertyTableInfo
    {
        ImGuiTableFlags tableFlags = ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_BordersInner | ImGuiTableFlags_PadOuterX;
        ImGuiTableColumnFlags labelColumnFlags = ImGuiTableColumnFlags_None;
        f32 labelColumnWidth = 0.0f;
        ImGuiTableColumnFlags valueColumnFlags = ImGuiTableColumnFlags_WidthStretch;
    };

    struct ImGuiPropertyInfo
    {
        std::string_view tooltip = { };
        std::optional<ImVec4> labelColor = std::nullopt;
    };

    struct ImGuiTextInputInfo
    {
        ImGuiInputTextFlags flags = ImGuiInputTextFlags_None;
        ImGuiInputTextCallback CharacterCallback = nullptr;
        void* userData = nullptr;

        f32 width = ImGui::GetContentRegionAvail().x;
    };

    enum class ImGuiFilePathInputType : bool
    {
        Select,
        Save
    };

    struct ImGuiFileSelectInputInfo
    {
        std::string_view message = { };
        std::string_view buttonText = { };
        const Sierra::Path* directoryPath = nullptr;

        bool allowFiles = true;
        bool allowDirectories = false;
        std::span<const std::string_view> allowedFileExtensions = { };

        f32 width = ImGui::GetContentRegionAvail().x;
    };

    struct ImGuiFileSaveInputInfo
    {
        std::string_view message = { };
        std::string_view buttonText = { };
        const Sierra::Path* directoryPath = nullptr;

        std::string_view fileName = { };
        std::span<const std::string_view> allowedFileExtensions = { };

        f32 width = ImGui::GetContentRegionAvail().x;
    };

    struct ImGuiNumericInputInfo
    {
        const void* step = nullptr;
        const void* min = nullptr;
        const void* max = nullptr;
        const char* format = nullptr;
        ImGuiSliderFlags dragFlags = ImGuiSliderFlags_None;      // Used by NumericInput()
        ImGuiInputTextFlags enterFlags = ImGuiInputTextFlags_None; // Used by NumericEnterInput()

        f32 width = ImGui::GetContentRegionAvail().x;
        ImDrawFlags drawFlags = ImDrawFlags_RoundCornersAll;
        f32 rounding = ImGui::GetStyle().FrameRounding;
    };

    struct ImGuiVectorInputInfo
    {
        const void* resetValues = nullptr;
        const void* step = nullptr;
        const void* min = nullptr;
        const void* max = nullptr;
        ImGuiSliderFlags flags = ImGuiSliderFlags_None;

        f32 width = ImGui::GetContentRegionAvail().x;
    };

    struct ImGuiColorInputInfo
    {
        ImGuiColorEditFlags flags = ImGuiColorEditFlags_None;
    };

    enum class ImGuiImageInputFitType : bool
    {
        Fit,
        Stretch
    };

    struct ImGuiImageInputInfo
    {
        Sierra::ShaderImage2D previewID = Sierra::NULL_IMAGE_2D;
        ImGuiImageInputFitType fitType = ImGuiImageInputFitType::Fit;

        const Sierra::Path* directoryPath = nullptr;
        std::span<const std::string_view> allowedFileExtensions = { };

        u32 imageWidth = 0;
        u32 imageHeight = 0;

        f32 width = ImGui::GetContentRegionAvail().x;
    };

    struct ImGuiButtonInfo
    {
        ImGuiButtonFlags flags = ImGuiButtonFlags_None;

        f32 width = ImGui::GetContentRegionAvail().x;
        ImDrawFlags drawFlags = ImDrawFlags_RoundCornersAll;
        f32 rounding = ImGui::GetStyle().FrameRounding;
    };

    struct ImGuiDropdownOption
    {
        const char* text = "Option";
        bool disabled = false;
    };

    struct ImGuiDropdownInfo
    {
        std::span<const ImGuiDropdownOption> options = { };
        ImGuiComboFlags flags = ImGuiComboFlags_None;

        f32 width = ImGui::GetContentRegionAvail().x;
    };

    struct ImGuiBadgeInfo
    {
        ImVec4 color = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
    };

    struct ImGuiProgressBarInfo
    {
        std::string_view overlay = { };
        ImVec4 color = ImGui::GetStyleColorVec4(ImGuiCol_PlotHistogram);

        f32 width = ImGui::GetContentRegionAvail().x;
    };

    struct ImGuiGraphInfo
    {
        size oldestSampleIndex = 0;
        f64 sampleRate = 0.0;
        std::string_view unit = { };
        ImVec4 color = ImGui::GetStyleColorVec4(ImGuiCol_PlotLines);

        f32 width = ImGui::GetContentRegionAvail().x;
        f32 height = 96.0f;
    };

    using ImGuiListInputLabelCallback = std::function<std::string(u32 index)>;

    template<typename T>
    using ImGuiListInputItemCallback = std::function<void(T&, u32 index)>;

    template<typename T>
    struct ImGuiListInputInfo
    {
        bool allowOperations = true;
        bool opened = false;
        const ImGuiListInputItemCallback<T>& ItemCallback;
        const ImGuiListInputLabelCallback& LabelCallback = [](const u32 i) -> std::string { return SR_FORMAT("{0}", i); };
    };

    template<NumericType Numeric>
    consteval ImGuiDataType NumericTypeToImGuiDataType()
    {
        if constexpr (std::is_same<Numeric, i8>())    return ImGuiDataType_S8;
        if constexpr (std::is_same<Numeric, u8>())   return ImGuiDataType_U8;
        if constexpr (std::is_same<Numeric, i16>())   return ImGuiDataType_S16;
        if constexpr (std::is_same<Numeric, u16>())  return ImGuiDataType_U16;
        if constexpr (std::is_same<Numeric, i32>())   return ImGuiDataType_S32;
        if constexpr (std::is_same<Numeric, u32>())  return ImGuiDataType_U32;
        if constexpr (std::is_same<Numeric, i64>())   return ImGuiDataType_S64;
        if constexpr (std::is_same<Numeric, u64>())  return ImGuiDataType_U64;
        if constexpr (std::is_same<Numeric, f32>()) return ImGuiDataType_Float;
        if constexpr (std::is_same<Numeric, f64>()) return ImGuiDataType_Double;
        return -1;
    }

    namespace ImGuiWidgets
    {
        [[nodiscard]] std::string TruncateText(f32 fontSize, std::string_view text, f32 maxWidth, ImFont* font = ImGui::GetFont());

        void HorizontalIndent(f32 indent = ImGui::GetStyle().IndentSpacing);
        void VerticalIndent(f32 indent = ImGui::GetStyle().IndentSpacing);
        void Indent(f32x2 indent = { ImGui::GetStyle().IndentSpacing, ImGui::GetStyle().IndentSpacing });

        void BeginHorizontalPadding(f32 padding = ImGui::GetStyle().WindowPadding.x);
        void BeginVerticalPadding(f32 padding = ImGui::GetStyle().WindowPadding.y);
        void BeginPadding(f32x2 padding = ImGui::GetStyle().WindowPadding);
        void EndPadding();

        bool BeginPropertyTable(const ImGuiPropertyTableInfo& tableInfo = { });
        void BeginProperty(std::string_view label, const ImGuiPropertyInfo& propertyInfo = { });
        void EndProperty();
        void EndPropertyTable();

        bool TextInput(const char* label, std::string& value, const ImGuiTextInputInfo& inputInfo = { });
        bool FileSelectInput(std::string_view label, Sierra::Path& value, const Sierra::PlatformContext& platformContext, const ImGuiFileSelectInputInfo& inputInfo = { });
        bool FileSaveInput(std::string_view label, Sierra::Path& value, const Sierra::PlatformContext& platformContext, const ImGuiFileSaveInputInfo& inputInfo = { });
        bool NumericInput(const char* label, void* value, ImGuiDataType dataType, const ImGuiNumericInputInfo& inputInfo = { });
        bool NumericEnterInput(const char* label, void* value, ImGuiDataType dataType, const ImGuiNumericInputInfo& inputInfo = { });
        bool VectorInput(std::string_view label, void* value, size length, ImGuiDataType dataType, const ImGuiVectorInputInfo& inputInfo = { });
        bool ColorInput(const char* label, f32x3& value, const ImGuiColorInputInfo& inputInfo = { });
        bool ColorInput(const char* label, f32x4& value, const ImGuiColorInputInfo& inputInfo = { });
        bool ImageInput(std::string_view label, Sierra::Path& value, const Sierra::PlatformContext& platformContext, const ImGuiImageInputInfo& inputInfo = { });

        bool Button(const char* label, const ImGuiButtonInfo& buttonInfo = { });
        bool Dropdown(const char* label, u32& value, const ImGuiDropdownInfo& dropdownInfo);

        void Badge(std::string_view text, const ImGuiBadgeInfo& badgeInfo = { });
        void ProgressBar(f32 fraction, const ImGuiProgressBarInfo& progressBarInfo = { });
        void Graph(std::string_view label, std::span<const f32> samples, const ImGuiGraphInfo& graphInfo = { });

        template<NumericType Numeric>
        bool NumericInput(const char* const label, Numeric& value, const Numeric min = std::numeric_limits<Numeric>::lowest(), const Numeric max = std::numeric_limits<Numeric>::max(), const Numeric step = Numeric(1))
        {
            const ImGuiNumericInputInfo inputInfo
            {
                .step = &step,
                .min = min != std::numeric_limits<Numeric>::lowest() ? &min : nullptr,
                .max = max != std::numeric_limits<Numeric>::max() ? &max : nullptr
            };

            return NumericInput(label, &value, NumericTypeToImGuiDataType<Numeric>(), inputInfo);
        }

        template<NumericType Numeric>
        bool NumericEnterInput(const char* const label, Numeric& value, const Numeric min = std::numeric_limits<Numeric>::lowest(), const Numeric max = std::numeric_limits<Numeric>::max(), const Numeric step = Numeric(1))
        {
            const ImGuiNumericInputInfo inputInfo
            {
                .step = &step,
                .min = min != std::numeric_limits<Numeric>::lowest() ? &min : nullptr,
                .max = max != std::numeric_limits<Numeric>::max() ? &max : nullptr
            };

            return NumericEnterInput(label, &value, NumericTypeToImGuiDataType<Numeric>(), inputInfo);
        }

        template<VectorType Vector>
        bool VectorInput(const std::string_view label, Vector* value, const Vector resetValues = { }, const typename Vector::value_type min = std::numeric_limits<typename Vector::value_type>::lowest(), const typename Vector::value_type max = std::numeric_limits<typename Vector::value_type>::max(), const typename Vector::value_type step = typename Vector::value_type(1))
        {
            const ImGuiVectorInputInfo inputInfo
            {
                .resetValues = &resetValues[0],
                .step = &step,
                .min = min != std::numeric_limits<typename Vector::value_type>::lowest() ? &min : nullptr,
                .max = max != std::numeric_limits<typename Vector::value_type>::max() ? &max : nullptr
            };

            return VectorInput(label, value, Vector::length(), NumericTypeToImGuiDataType<typename Vector::value_type>(), inputInfo);
        }

        template<typename T>
        void ListInput(const std::string_view label, std::vector<T>& values, const ImGuiListInputInfo<T>& inputInfo)
        {
            const ImGuiID ID = ImGui::GetID(&values);

            ImGuiStorage& storage = *ImGui::GetStateStorage();
            const std::function Popup = [ID, &storage, &values, &inputInfo]() -> void
            {
                if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) ImGui::OpenPopup(ID);
                if (ImGui::BeginPopupEx(ID, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar))
                {
                    if (ImGui::MenuItem("Add Item", nullptr, false, inputInfo.allowOperations))
                    {
                        if constexpr (std::is_default_constructible_v<T>)
                        {
                            values.emplace_back();
                        }
                        storage.SetBool(ID, true);
                    }
                    if (ImGui::MenuItem("Pop Item", nullptr, false, inputInfo.allowOperations && !values.empty()))
                    {
                        values.pop_back();
                        if (values.empty()) storage.SetBool(ID, false);
                    }
                    if (ImGui::MenuItem("Clear", nullptr, false, inputInfo.allowOperations && !values.empty()))
                    {
                        values.clear();
                        storage.SetBool(ID, false);
                    }
                    ImGui::EndPopup();
                }
            };

            const ImVec4 frameColor = ImGui::GetStyle().Colors[ImGuiCol_FrameBg];
            ImGui::PushStyleColor(ImGuiCol_Header,       frameColor);
            ImGui::PushStyleColor(ImGuiCol_HeaderActive, frameColor);

            ImGui::SetNextItemOpen(storage.GetBool(ID, false));
            ImGui::SetNextItemOpen(inputInfo.opened, ImGuiCond_FirstUseEver);

            const std::string sizeLabel = SR_FORMAT("Size: {0}", values.size(), label);
            if (ImGui::TreeNodeBehavior(ID, ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_FramePadding, sizeLabel.c_str(), sizeLabel.c_str() + sizeLabel.size()))
            {
                Popup();

                constexpr ImGuiPropertyTableInfo TABLE_INFO =
                {
                    .tableFlags = ImGuiTableFlags_BordersInner | ImGuiTableFlags_SizingFixedFit,
                    .valueColumnFlags = ImGuiTableColumnFlags_WidthStretch
                };

                if (BeginPropertyTable(TABLE_INFO))
                {
                    for (u32 i = 0; i < values.size(); i++)
                    {
                        BeginProperty(inputInfo.LabelCallback(i));
                        {
                            inputInfo.ItemCallback(values[i], i);
                        }
                        EndProperty();
                    }

                    EndPropertyTable();
                }

                ImGui::TreePop();
            }
            else
            {
                Popup();
            }

            ImGui::PopStyleColor(2);
        }
    }

}
