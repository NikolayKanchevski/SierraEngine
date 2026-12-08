//
// Created by Nikolay Kanchevski on 11.11.26.
//

#include "ModelSerializeWizard.h"

#include "MaterialSerializeWizard.h"
#include "TextureSerializeWizard.h"

#include "../../../Assets/Models/Loaders/AutoModelLoader.h"
#include "../../../Assets/Models/Optimizers/ZeuxMeshOptimizer.h"
#include "../../../Assets/Models/Serializers/YAMLModelSerializer.h"

namespace SierraEngine
{

    namespace
    {
        [[nodiscard]] std::optional<LoadedModel> LoadModel(const Sierra::FileManager& fileManager, const Sierra::Path& filePath) noexcept
        {
            std::unique_ptr<Sierra::FileStream> fileStream = nullptr;
            if (fileManager.OpenFileStream({ .filePath = filePath, .access = Sierra::StreamAccess::ReadOnly }, fileStream) != Sierra::PathResult::Success)
            {
                APP_WARNING("Could not open file [{0}] to load model from it", filePath.GetString());
                return std::nullopt;
            }

            std::optional<LoadedModel> model = AutoModelLoader::Load({ .stream = *fileStream });
            if (!model.has_value())
            {
                APP_WARNING("Failed to load model [{0}]", filePath.GetString());
                return std::nullopt;
            }

            return model;
        }
    }

    /* --- CONSTRUCTORS --- */

    ModelSerializeWizard::ModelSerializeWizard(const ModelSerializeWizardCreateInfo& createInfo)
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
        if (createInfo.inputFilePath != nullptr)
        {
            pendingInputFilePath = *createInfo.inputFilePath;
        }
    }

    /* --- POLLING METHODS --- */

    bool ModelSerializeWizard::Draw(const ApplicationFrame& applicationFrame, const CommandFrame&)
    {
        if (const std::optional<Sierra::Path> newInputFilePath = std::exchange(pendingInputFilePath, std::nullopt); newInputFilePath.has_value())
        {
            LoadInputFile(applicationFrame.platformContext, *newInputFilePath);
        }

        bool open = BeginWizard("Model Serialize Wizard");
        if (open)
        {
            DrawFileInputHeader(applicationFrame.platformContext);
            DrawMetadataMenu(metadata);
            DrawSerializeInfoMenu();

            constexpr std::array OPTIONS
            {
                ImGuiDropdownOption { .text = "YAML" }
            };

            if (DrawFileOutputFooter(applicationFrame.platformContext, modelFormatIndex, OPTIONS))
            {
                if (Serialize(applicationFrame))
                {
                    open = false;
                }
            }

            EndWizard();
        }

        return open;
    }

    /* --- SETTER METHODS --- */

    void ModelSerializeWizard::SetInputFilePath(const Sierra::Path& givenInputFilePath) noexcept
    {
        // Loading needs the file manager of the current frame, so it is deferred to the start of the next draw
        pendingInputFilePath = givenInputFilePath;
    }

    /* --- PRIVATE METHODS --- */

    void ModelSerializeWizard::LoadInputFile(const Sierra::PlatformContext& platformContext, const Sierra::Path& givenInputFilePath) noexcept
    {
        std::optional<LoadedModel> loadedModel = LoadModel(platformContext.GetFileManager(), givenInputFilePath);
        if (!loadedModel.has_value())
        {
            FileInputWizard::SetInputFilePath({ });
            model = std::nullopt;

            APP_WARNING("File [{0}] cannot be serialized, as its model data failed to load", givenInputFilePath.GetString());
            return;
        }

        FileInputWizard::SetInputFilePath(givenInputFilePath);
        FileOutputWizard::SetOutputFilePath(Sierra::Path(givenInputFilePath).ChangeExtension(OUTPUT_FILE_EXTENSION));
        DefaultMetadata(metadata, givenInputFilePath.GetStem(), platformContext);

        model = std::move(loadedModel);
    }

    bool ModelSerializeWizard::Serialize(const ApplicationFrame& applicationFrame) noexcept
    {
        if (!model.has_value())
        {
            return false;
        }

        const Sierra::Path& outputDataFilePath = GetOutputFilePath();
        if (outputDataFilePath.IsEmpty())
        {
            APP_WARNING("Cannot serialize model [{0}] at invalid location [{1}]", metadata.name, outputDataFilePath.GetString());
            return false;
        }

        const ModelSerializeFormat format = static_cast<ModelSerializeFormat>(modelFormatIndex);
        std::unique_ptr<ModelSerializer> serializer = nullptr;

        switch (format)
        {
            case ModelSerializeFormat::YAML: { serializer = std::make_unique<YAMLModelSerializer>(); break; }
        }

        std::unique_ptr<MeshOptimizer> meshOptimizer = nullptr;
        switch (meshOptimization)
        {
            case MeshOptimization::None: { break; }
            case MeshOptimization::Zeux: { meshOptimizer = std::make_unique<ZeuxMeshOptimizer>(); break; }
        }

        const ModelSerializeInfo serializeInfo
        {
            .metadata = metadata,
            .settings = settings,
            .textureCompressionSettings = textureCompressionSettings,
            .meshCompressionSettings = meshCompressionSettings,
            .meshOptimizer = meshOptimizer.get(),
            .model = *model
        };

        ModelID ID = { };
        SerializedModelDependencies dependencies = { };
        const std::optional<SerializedModel> serializedModel = serializer->Serialize(serializeInfo, dependencies, ID);

        if (!serializedModel.has_value())
        {
            APP_WARNING("Could not serialize model [{0}]", metadata.name);
            return false;
        }

        if (!WriteAssetFiles(applicationFrame.platformContext.GetFileManager(), outputDataFilePath, *serializedModel))
        {
            APP_WARNING("Failed to write serialized model to file storage");
            return false;
        }

        const Sierra::Path outputDirectoryPath = outputDataFilePath.GetParentPath() / GetInputFilePath().GetStem();
        for (const std::optional<SerializedModelMeshDependency>& dependency : dependencies.meshes)
        {
            if (!dependency.has_value())
                continue;

            const Sierra::Path filePath = outputDirectoryPath / "Meshes" / SR_FORMAT("{0}{1}", dependency->name, MESH_OUTPUT_FILE_EXTENSION);
            APP_WARNING_IF(!WriteAssetFiles(applicationFrame.platformContext.GetFileManager(), filePath, dependency->mesh), "Could not write serialized model's mesh dependency to file storage");
        }

        for (const std::optional<SerializedModelTextureDependency>& dependency : dependencies.textures)
        {
            if (!dependency.has_value())
                continue;

            const Sierra::Path filePath = outputDirectoryPath / "Textures" / SR_FORMAT("{0}{1}", dependency->name, TextureSerializeWizard::OUTPUT_FILE_EXTENSION);
            APP_WARNING_IF(!WriteAssetFiles(applicationFrame.platformContext.GetFileManager(), filePath, dependency->texture), "Could not write serialized model's texture dependency to file storage");
        }

        for (const std::optional<SerializedModelMaterialDependency>& dependency : dependencies.materials)
        {
            if (!dependency.has_value())
                continue;

            const Sierra::Path filePath = outputDirectoryPath / "Materials" / SR_FORMAT("{0}{1}", dependency->name, MaterialSerializeWizard::OUTPUT_FILE_EXTENSION);
            APP_WARNING_IF(!WriteAssetFiles(applicationFrame.platformContext.GetFileManager(), filePath, dependency->material), "Could not write serialized model's material dependency to file storage");
        }

        return true;
    }

    void ModelSerializeWizard::DrawSerializeInfoMenu() noexcept
    {
        if (ImGui::TreeNodeEx("Serialize Info", MENU_TREE_FLAGS))
        {
            if (ImGuiWidgets::BeginPropertyTable())
            {
                ImGuiWidgets::BeginProperty("Mesh Optimization");
                {
                    constexpr std::array OPTIONS
                    {
                        ImGuiDropdownOption { .text = "None" },
                        ImGuiDropdownOption { .text = "Zeux" }
                    };

                    if (uint32 meshOptimizationIndex = static_cast<uint32>(meshOptimization); ImGuiWidgets::Dropdown("##MeshOptimizationDropdown", meshOptimizationIndex, { .options = OPTIONS }))
                    {
                        meshOptimization = static_cast<MeshOptimization>(meshOptimizationIndex);
                    }
                }
                ImGuiWidgets::EndProperty();

                ImGuiWidgets::BeginProperty("Mesh Compression");
                {
                    constexpr std::array OPTIONS
                    {
                        ImGuiDropdownOption { .text = "None" }
                    };

                    if (uint32 meshCompressionIndex = static_cast<uint32>(meshCompressionSettings.compression); ImGuiWidgets::Dropdown("##MeshCompressionDropdown", meshCompressionIndex, { .options = OPTIONS }))
                    {
                        meshCompressionSettings.compression = static_cast<MeshCompression>(meshCompressionIndex);
                    }
                }
                ImGuiWidgets::EndProperty();

                ImGuiWidgets::BeginProperty("Texture Compression");
                {
                    constexpr std::array OPTIONS
                    {
                        ImGuiDropdownOption { .text = "None" },
                        ImGuiDropdownOption { .text = "Basis Universal" }
                    };

                    if (uint32 textureCompressionIndex = static_cast<uint32>(textureCompressionSettings.compression); ImGuiWidgets::Dropdown("##TextureCompressionDropdown", textureCompressionIndex, { .options = OPTIONS }))
                    {
                        textureCompressionSettings.compression = static_cast<TextureCompression>(textureCompressionIndex);
                    }
                }
                ImGuiWidgets::EndProperty();

                if (textureCompressionSettings.compression != TextureCompression::None)
                {
                    constexpr std::array LEVEL_OPTIONS
                    {
                        ImGuiDropdownOption { .text = "Lowest" },
                        ImGuiDropdownOption { .text = "Low" },
                        ImGuiDropdownOption { .text = "Standard" },
                        ImGuiDropdownOption { .text = "High" },
                        ImGuiDropdownOption { .text = "Highest" }
                    };

                    ImGuiWidgets::BeginProperty("Texture Compression Level");
                    {
                        if (uint32 compressionLevelIndex = static_cast<uint32>(textureCompressionSettings.aggressiveness); ImGuiWidgets::Dropdown("##TextureCompressionAggressivenessDropdown", compressionLevelIndex, { .options = LEVEL_OPTIONS }))
                        {
                            textureCompressionSettings.aggressiveness = static_cast<TextureCompressionAggressiveness>(compressionLevelIndex);
                        }
                    }
                    ImGuiWidgets::EndProperty();

                    ImGuiWidgets::BeginProperty("Texture Quality Level");
                    {
                        if (uint32 qualityLevelIndex = static_cast<uint32>(textureCompressionSettings.quality); ImGuiWidgets::Dropdown("##TextureQualityDropdown", qualityLevelIndex, { .options = LEVEL_OPTIONS }))
                        {
                            textureCompressionSettings.quality = static_cast<TextureCompressionQuality>(qualityLevelIndex);
                        }
                    }
                    ImGuiWidgets::EndProperty();
                }

                ImGuiWidgets::EndPropertyTable();
            }
            ImGui::TreePop();
        }
    }

}
