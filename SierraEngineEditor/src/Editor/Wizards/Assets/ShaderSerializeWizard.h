//
// Created by Nikolay Kanchevski on 23.11.26.
//

#pragma once

#include "../FileInputWizard.h"
#include "../AssetSerializeWizard.h"

#include "../../../Assets/Shaders/Compilers/SlangShaderCompiler.h"

namespace SierraEngine
{

    struct ShaderSerializeWizardCreateInfo
    {
        const Sierra::PlatformContext& platformContext;
        const Sierra::Path* inputFilePath = nullptr;
        const Sierra::Path* outputDirectoryPath = nullptr;
    };

    class ShaderSerializeWizard final : public FileInputWizard, public AssetSerializeWizard
    {
    public:
        /* --- CONSTANTS --- */
        constexpr static std::array<std::string_view, 1> INPUT_FILE_EXTENSIONS = { SlangShaderCompiler::SOURCE_FILE_EXTENSION };
        constexpr static std::string_view OUTPUT_FILE_EXTENSION = ".shader";

        /* --- CONSTRUCTORS --- */
        explicit ShaderSerializeWizard(const ShaderSerializeWizardCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        [[nodiscard]] bool Draw(const ApplicationFrame& applicationFrame, const CommandFrame& commandFrame) override;

        /* --- COPY SEMANTICS --- */
        ShaderSerializeWizard(const ShaderSerializeWizard&) = delete;
        ShaderSerializeWizard& operator=(const ShaderSerializeWizard&) = delete;

        /* --- MOVE SEMANTICS --- */
        ShaderSerializeWizard(ShaderSerializeWizard&&) = delete;
        ShaderSerializeWizard& operator=(ShaderSerializeWizard&&) = delete;

        /* --- DESTRUCTOR --- */
        ~ShaderSerializeWizard() noexcept override = default;

    protected:
        /* --- SETTER METHODS --- */
        void SetInputFilePath(const Sierra::Path& inputFilePath) noexcept override;

    private:
        enum class ShaderSerializeFormat : uint8
        {
            YAML
        };

        struct CompiledEntryPoint
        {
            ShaderEntryPoint entryPoint = { };
            bool included = true;
        };

        AssetMetadata metadata = { };
        uint32 shaderFormatIndex = 0;

        std::unique_ptr<SlangShaderCompiler> compiler = nullptr;
        std::vector<CompiledEntryPoint> entryPoints = { };
        std::vector<uint8> buffer = { };

        std::string statusMessage = { };
        Sierra::AlertSeverity statusSeverity = Sierra::AlertSeverity::Info;

        std::optional<Sierra::Path> pendingInputFilePath = std::nullopt;
        void LoadInputFile(const Sierra::FileManager& fileManager, const Sierra::Path& inputFilePath);

        bool Compile(const Sierra::FileManager& fileManager);
        [[nodiscard]] bool Serialize(const ApplicationFrame& applicationFrame);
        void UpdateStatus(std::string message, Sierra::AlertSeverity severity) noexcept;

        void DrawEntryPointsMenu(const Sierra::FileManager& fileManager);
        void DrawStatus() const noexcept;

    };

}
