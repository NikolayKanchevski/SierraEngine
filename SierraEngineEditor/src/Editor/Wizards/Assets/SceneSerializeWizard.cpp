//
// Created by Nikolay Kanchevski on 30.11.26.
//

#include "SceneSerializeWizard.h"

#include "../../../Assets/Scenes/Serializers/YAMLSceneSerializer.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    SceneSerializeWizard::SceneSerializeWizard(const SceneSerializeWizardCreateInfo& createInfo) noexcept
        : AssetSerializeWizard({
            .outputFileExtension = OUTPUT_FILE_EXTENSION,
            .outputDirectoryPath = createInfo.outputDirectoryPath
          }),
          scene(&createInfo.scene)
    {
        metadata.author = createInfo.platformContext.GetUserName();
        metadata.name = std::string(createInfo.scene.GetName());
    }

    /* --- POLLING METHODS --- */

    bool SceneSerializeWizard::Draw(const ApplicationFrame& applicationFrame, const CommandFrame& commandFrame)
    {
        bool open = BeginWizard("Scene Serialize Wizard");
        if (open)
        {
            DrawMetadataMenu(metadata);

            constexpr std::array OPTIONS
            {
                ImGuiDropdownOption { .text = "YAML" }
            };

            if (DrawFileOutputFooter(applicationFrame.platformContext, sceneFormatIndex, OPTIONS))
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

    bool SceneSerializeWizard::Serialize(const ApplicationFrame& applicationFrame) noexcept
    {
        const SceneSerializeFormat format = static_cast<SceneSerializeFormat>(sceneFormatIndex);

        std::unique_ptr<SceneSerializer> serializer = nullptr;
        switch (format)
        {
            case SceneSerializeFormat::YAML: { serializer = std::make_unique<YAMLSceneSerializer>(); break; }
        }

        SceneID ID = { };
        const std::optional<SerializedScene> serializedScene = serializer->Serialize({ .metadata = metadata, .scene = *scene }, ID);
        if (!serializedScene.has_value())
        {
            APP_WARNING("Could not serialize scene [{0}]", metadata.name);
            return false;
        }

        const Sierra::Path& outputDataFilePath = GetOutputFilePath();
        if (outputDataFilePath.IsEmpty())
        {
            APP_WARNING("Cannot serialize scene [{0}] at invalid location [{1}]", metadata.name, outputDataFilePath.GetString());
            return false;
        }

        if (!WriteAssetFiles(applicationFrame.platformContext.GetFileManager(), outputDataFilePath, *serializedScene))
        {
            APP_WARNING("Failed to write serialized scene to file storage");
            return false;
        }

        return true;
    }

}
