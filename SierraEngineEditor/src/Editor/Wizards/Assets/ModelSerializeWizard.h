//
// Created by Nikolay Kanchevski on 11.11.26.
//

#pragma once

#include <SierraEngine/src/Assets/Models/ModelSerializer.h>

#include "../FileInputWizard.h"
#include "../AssetSerializeWizard.h"

namespace SierraEngine
{

    struct ModelSerializeWizardCreateInfo
    {
        const Sierra::Path* inputFilePath = nullptr;
        const Sierra::Path* outputDirectoryPath = nullptr;
    };

    class ModelSerializeWizard final : public FileInputWizard, public AssetSerializeWizard
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit ModelSerializeWizard(const ModelSerializeWizardCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        [[nodiscard]] bool Draw(const ApplicationFrame& applicationFrame, const CommandFrame& commandFrame) override;

        /* --- CONSTANTS --- */
        constexpr static std::array<std::string_view, 2> INPUT_FILE_EXTENSIONS = { ".glb", ".gltf" };
        constexpr static std::string_view OUTPUT_FILE_EXTENSION = ".model";

        // Meshes are only serialized as dependencies of models
        constexpr static std::string_view MESH_OUTPUT_FILE_EXTENSION = ".mesh";

        /* --- COPY SEMANTICS --- */
        ModelSerializeWizard(const ModelSerializeWizard&) = delete;
        ModelSerializeWizard& operator=(const ModelSerializeWizard&) = delete;

        /* --- MOVE SEMANTICS --- */
        ModelSerializeWizard(ModelSerializeWizard&&) = delete;
        ModelSerializeWizard& operator=(ModelSerializeWizard&&) = delete;

        /* --- DESTRUCTOR --- */
        ~ModelSerializeWizard() noexcept override = default;

    protected:
        /* --- SETTER METHODS --- */
        void SetInputFilePath(const Sierra::Path& inputFilePath) noexcept override;

    private:
        enum class ModelSerializeFormat : uint8
        {
            YAML
        };

        enum class MeshOptimization : uint8
        {
            None,
            Zeux
        };

        uint32 modelFormatIndex = 0;
        std::optional<LoadedModel> model = std::nullopt;

        // NOTE: Serialize info cannot be stored directly, as it references the loaded model
        AssetMetadata metadata = { };
        ModelSettings settings = { };
        TextureCompressionSettings textureCompressionSettings = { };
        MeshCompressionSettings meshCompressionSettings = { };
        MeshOptimization meshOptimization = MeshOptimization::Zeux;

        std::optional<Sierra::Path> pendingInputFilePath = std::nullopt;
        void LoadInputFile(const Sierra::PlatformContext& platformContext, const Sierra::Path& inputFilePath) noexcept;

        bool Serialize(const ApplicationFrame& applicationFrame) noexcept;
        void DrawSerializeInfoMenu() noexcept;

    };

}
