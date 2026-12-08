//
// Created by Nikolay Kanchevski on 23.11.26.
//

#include "ShaderSerializeWizard.h"

#include "../../../Assets/Shaders/Serializers/YAMLShaderSerializer.h"

namespace SierraEngine
{

    namespace
    {
        constexpr ImColor INFO_COLOR    = { 0.40f, 0.80f, 0.45f, 1.0f };
        constexpr ImColor WARNING_COLOR = { 0.95f, 0.75f, 0.30f, 1.0f };
        constexpr ImColor ERROR_COLOR   = { 0.95f, 0.35f, 0.35f, 1.0f };

        constexpr ImGuiTableFlags ENTRY_POINT_TABLE_FLAGS = ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_BordersInner | ImGuiTableFlags_PadOuterX;

        [[nodiscard]] std::string_view ShaderTypeToString(const Sierra::ShaderType type) noexcept
        {
            switch (type)
            {
                case Sierra::ShaderType::Undefined:     break;
                case Sierra::ShaderType::Vertex:        return "Vertex";
                case Sierra::ShaderType::Fragment:      return "Fragment";
                case Sierra::ShaderType::Compute:       return "Compute";
            }

            return "Undefined";
        }

        [[nodiscard]] std::string FormatSize(const size bytes)
        {
            constexpr std::array<std::string_view, 4> UNITS = { "B", "KB", "MB", "GB" };

            size unit = 0;
            float64 value = static_cast<float64>(bytes);

            while (value >= 1024.0 && unit < UNITS.size() - 1)
            {
                value /= 1024.0;
                unit++;
            }

            if (unit == 0) return SR_FORMAT("{0} B", bytes);
            return SR_FORMAT("{0:.1f} {1}", value, UNITS[unit]);
        }

        void TableText(const std::string_view text)
        {
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(text.data(), text.data() + text.size());
        }
    }

    /* --- CONSTRUCTORS --- */

    ShaderSerializeWizard::ShaderSerializeWizard(const ShaderSerializeWizardCreateInfo& createInfo)
        : FileInputWizard({
            .inputFileExtensions = INPUT_FILE_EXTENSIONS,
            .inputFilePath = createInfo.inputFilePath,
            .outputFileExtension = OUTPUT_FILE_EXTENSION,
            .outputDirectoryPath = createInfo.outputDirectoryPath
          }),
          AssetSerializeWizard({
            .inputFileExtensions = INPUT_FILE_EXTENSIONS,
            .inputFilePath = createInfo.inputFilePath,
            .outputFileExtension = OUTPUT_FILE_EXTENSION,
            .outputDirectoryPath = createInfo.outputDirectoryPath
          })
    {
        DefaultMetadata(metadata, "Shader", createInfo.platformContext);

        if (createInfo.inputFilePath != nullptr)
        {
            pendingInputFilePath = *createInfo.inputFilePath;
        }
    }

    /* --- POLLING METHODS --- */

    bool ShaderSerializeWizard::Draw(const ApplicationFrame& applicationFrame, const CommandFrame&)
    {
        const Sierra::FileManager& fileManager = applicationFrame.platformContext.GetFileManager();
        if (const std::optional<Sierra::Path> newInputFilePath = std::exchange(pendingInputFilePath, std::nullopt); newInputFilePath.has_value())
        {
            LoadInputFile(fileManager, *newInputFilePath);
        }

        bool open = BeginWizard("Shader Serialize Wizard");
        if (open)
        {
            DrawFileInputHeader(applicationFrame.platformContext);
            DrawMetadataMenu(metadata);
            DrawEntryPointsMenu(fileManager);
            DrawStatus();

            constexpr std::array FORMAT_OPTIONS
            {
                ImGuiDropdownOption { .text = "YAML" }
            };

            if (DrawFileOutputFooter(applicationFrame.platformContext, shaderFormatIndex, FORMAT_OPTIONS) && Serialize(applicationFrame))
            {
                open = false;
            }

            EndWizard();
        }

        return open;
    }

    /* --- SETTER METHODS --- */

    void ShaderSerializeWizard::SetInputFilePath(const Sierra::Path& givenInputFilePath) noexcept
    {
        pendingInputFilePath = givenInputFilePath;
    }

    /* --- PRIVATE METHODS --- */

    void ShaderSerializeWizard::LoadInputFile(const Sierra::FileManager& fileManager, const Sierra::Path& givenInputFilePath)
    {
        FileInputWizard::SetInputFilePath(givenInputFilePath);
        metadata.name = givenInputFilePath.GetStem();

        const Sierra::Path& currentOutputFilePath = GetOutputFilePath();
        const Sierra::Path outputDirectoryPath = !currentOutputFilePath.IsEmpty() ? currentOutputFilePath.GetParentPath() : givenInputFilePath.GetParentPath();
        FileOutputWizard::SetOutputFilePath(outputDirectoryPath / Sierra::Path(givenInputFilePath.GetFileName()).ChangeExtension(OUTPUT_FILE_EXTENSION));

        entryPoints.clear();
        buffer.clear();
        Compile(fileManager);
    }

    bool ShaderSerializeWizard::Compile(const Sierra::FileManager& fileManager)
    {
        const Sierra::Path& sourceFilePath = GetInputFilePath();

        std::unique_ptr<Sierra::FileStream> sourceFileStream = nullptr;
        if (fileManager.OpenFileStream({ .filePath = sourceFilePath, .access = Sierra::StreamAccess::ReadOnly }, sourceFileStream) != Sierra::PathResult::Success)
        {
            entryPoints.clear();
            buffer.clear();

            UpdateStatus(SR_FORMAT("Could not open shader source [{0}]", sourceFilePath.GetString()), Sierra::AlertSeverity::Error);
            return false;
        }

        if (compiler == nullptr) compiler = std::make_unique<SlangShaderCompiler>();

        std::optional<CompiledShader> compiledShader = compiler->Compile({ .fileStream = *sourceFileStream, .fileManager = fileManager });
        if (!compiledShader.has_value())
        {
            entryPoints.clear();
            buffer.clear();

            UpdateStatus(SR_FORMAT("Could not compile [{0}], see the Log panel for its diagnostics", sourceFilePath.GetFileName()), Sierra::AlertSeverity::Error);
            return false;
        }

        std::vector<CompiledEntryPoint> compiledEntryPoints = { };
        compiledEntryPoints.reserve(compiledShader->entryPoints.size());

        for (ShaderEntryPoint& entryPoint : compiledShader->entryPoints)
        {
            const auto iterator = std::ranges::find_if(entryPoints, [&entryPoint](const CompiledEntryPoint& other) -> bool { return other.entryPoint.name == entryPoint.name; });
            const bool included = iterator == entryPoints.end() || iterator->included;

            compiledEntryPoints.push_back({ .entryPoint = std::move(entryPoint), .included = included });
        }

        entryPoints = std::move(compiledEntryPoints);
        buffer = std::move(compiledShader->buffer);

        UpdateStatus(SR_FORMAT("Compiled [{0}] entry point{1} from [{2}]", entryPoints.size(), entryPoints.size() == 1 ? "" : "s", sourceFilePath.GetFileName()), Sierra::AlertSeverity::Info);
        return true;
    }

    bool ShaderSerializeWizard::Serialize(const ApplicationFrame& applicationFrame)
    {
        if (GetInputFilePath().IsEmpty())
        {
            UpdateStatus("Cannot serialize shader, as no Slang source has been selected", Sierra::AlertSeverity::Error);
            return false;
        }

        const Sierra::Path& shaderOutputFilePath = GetOutputFilePath();
        if (shaderOutputFilePath.IsEmpty())
        {
            UpdateStatus(SR_FORMAT("Cannot serialize shader [{0}], as no output location has been specified", metadata.name), Sierra::AlertSeverity::Error);
            return false;
        }

        // Compiled again, as the source or what it includes may have been edited since
        std::vector<std::string> reviewedEntryPointNames = { };
        reviewedEntryPointNames.reserve(entryPoints.size());
        for (const CompiledEntryPoint& compiledEntryPoint : entryPoints)
        {
            reviewedEntryPointNames.push_back(compiledEntryPoint.entryPoint.name);
        }

        const Sierra::FileManager& fileManager = applicationFrame.platformContext.GetFileManager();
        if (!Compile(fileManager))
            return false;

        if (!std::ranges::equal(entryPoints, reviewedEntryPointNames, [](const CompiledEntryPoint& compiledEntryPoint, const std::string& name) -> bool { return compiledEntryPoint.entryPoint.name == name; }))
        {
            UpdateStatus(SR_FORMAT("Entry points of [{0}] have changed since it was last compiled, so review them and serialize again", GetInputFilePath().GetFileName()), Sierra::AlertSeverity::Warning);
            return false;
        }

        std::vector<ShaderEntryPoint> includedEntryPoints = { };
        includedEntryPoints.reserve(entryPoints.size());
        for (const CompiledEntryPoint& compiledEntryPoint : entryPoints)
        {
            if (compiledEntryPoint.included) includedEntryPoints.push_back(compiledEntryPoint.entryPoint);
        }

        if (includedEntryPoints.empty())
        {
            UpdateStatus(SR_FORMAT("Cannot serialize shader [{0}], as none of its entry points are included", metadata.name), Sierra::AlertSeverity::Error);
            return false;
        }

        std::unique_ptr<ShaderSerializer> serializer = nullptr;
        switch (static_cast<ShaderSerializeFormat>(shaderFormatIndex))
        {
            case ShaderSerializeFormat::YAML: { serializer = std::make_unique<YAMLShaderSerializer>(); break; }
        }

        const ShaderSerializeInfo serializeInfo
        {
            .metadata = metadata,
            .entryPoints = includedEntryPoints,
            .buffer = buffer
        };

        ShaderID ID = { };
        const std::optional<SerializedShader> serializedShader = serializer->Serialize(serializeInfo, ID);
        if (!serializedShader.has_value())
        {
            UpdateStatus(SR_FORMAT("Could not serialize shader [{0}], see the Log panel for why", metadata.name), Sierra::AlertSeverity::Error);
            return false;
        }

        if (!WriteAssetFiles(fileManager, shaderOutputFilePath, *serializedShader))
        {
            UpdateStatus(SR_FORMAT("Could not write serialized shader [{0}] to [{1}]", metadata.name, shaderOutputFilePath.GetString()), Sierra::AlertSeverity::Error);
            return false;
        }

        APP_INFO("Serialized shader [{0}] with [{1}] entry point{2} to [{3}]", metadata.name, includedEntryPoints.size(), includedEntryPoints.size() == 1 ? "" : "s", shaderOutputFilePath.GetString());
        return true;
    }

    void ShaderSerializeWizard::UpdateStatus(std::string message, const Sierra::AlertSeverity severity) noexcept
    {
        statusMessage = std::move(message);
        statusSeverity = severity;
    }

    void ShaderSerializeWizard::DrawEntryPointsMenu(const Sierra::FileManager& fileManager)
    {
        if (ImGui::TreeNodeEx("Entry Points", MENU_TREE_FLAGS))
        {
            if (entryPoints.empty())
            {
                ImGui::TextDisabled("%s", GetInputFilePath().IsEmpty() ? "Select a Slang source to list its entry points" : "Entry points are listed once the source compiles");
            }
            else if (ImGui::BeginTable("##EntryPointsTable", 5, ENTRY_POINT_TABLE_FLAGS))
            {
                ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableSetupColumn("Type");
                ImGui::TableSetupColumn("SPIR-V");
                ImGui::TableSetupColumn("Metal (macOS)");
                ImGui::TableSetupColumn("Metal (iOS)");
                ImGui::TableHeadersRow();

                for (uint32 i = 0; i < entryPoints.size(); i++)
                {
                    CompiledEntryPoint& compiledEntryPoint = entryPoints[i];
                    const ShaderEntryPoint& entryPoint = compiledEntryPoint.entryPoint;

                    ImGui::PushID(static_cast<int>(i));
                    ImGui::TableNextRow();

                    ImGui::TableNextColumn();
                    ImGui::Checkbox(entryPoint.name.c_str(), &compiledEntryPoint.included);

                    TableText(ShaderTypeToString(entryPoint.type));
                    TableText(FormatSize(entryPoint.spirvCodeMemorySize));
                    TableText(FormatSize(entryPoint.macOSMetalCodeMemorySize));
                    TableText(FormatSize(entryPoint.iOSMetalCodeMemorySize));

                    ImGui::PopID();
                }

                ImGui::EndTable();
            }

            ImGui::BeginDisabled(GetInputFilePath().IsEmpty());
            if (ImGui::Button("Recompile", { ImGui::GetContentRegionAvail().x, 0.0f }))
            {
                Compile(fileManager);
            }
            ImGui::EndDisabled();

            ImGui::TreePop();
        }
    }

    void ShaderSerializeWizard::DrawStatus() const noexcept
    {
        if (statusMessage.empty())
            return;

        ImColor color = INFO_COLOR;
        switch (statusSeverity)
        {
            case Sierra::AlertSeverity::Info:
            case Sierra::AlertSeverity::Question:       { color = INFO_COLOR; break; }
            case Sierra::AlertSeverity::Warning:        { color = WARNING_COLOR; break; }
            case Sierra::AlertSeverity::Error:          { color = ERROR_COLOR; break; }
        }

        ImGui::PushStyleColor(ImGuiCol_Text, color.Value);
        ImGui::TextWrapped("%s", statusMessage.c_str());
        ImGui::PopStyleColor();
    }

}
