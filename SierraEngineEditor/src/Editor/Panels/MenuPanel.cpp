//
// Created by Nikolay Kanchevski on 4.11.25.
//

#include "MenuPanel.h"

#include <Sierra/src/Memory/ReadStream.h>
#include <SierraEngine/src/Scene/Components/ShapeRenderer.h>

#include "../Wizards/Assets/MaterialSerializeWizard.h"
#include "../Wizards/Assets/TextureSerializeWizard.h"
#include "../Wizards/Assets/ModelSerializeWizard.h"
#include "../Wizards/Assets/ShaderSerializeWizard.h"
#include "../Wizards/Assets/SceneSerializeWizard.h"
#include "../../Assets/Scenes/Importers/AutoSceneImporter.h"

namespace SierraEngine
{

    namespace
    {
        void SerializeMaterial(const ApplicationFrame& applicationFrame, const EditorFrame& editorFrame)
        {
            const Sierra::Path assetsDirectoryPath = applicationFrame.project.GetAssetDirectoryPath();

            const MaterialSerializeWizardCreateInfo createInfo
            {
                .platformContext = applicationFrame.platformContext,
                .outputDirectoryPath = &assetsDirectoryPath
            };

            std::unique_ptr<Modal> modal = std::make_unique<MaterialSerializeWizard>(createInfo);
            editorFrame.modalManager.PushModal(std::move(modal));
        }

        void SerializeTexture(const ApplicationFrame& applicationFrame, const EditorFrame& editorFrame)
        {
            const std::vector<Sierra::Path> filePath = applicationFrame.platformContext.OpenPathSelectionDialog({ .allowedFileExtensions = TextureSerializeWizard::INPUT_FILE_EXTENSIONS });
            if (filePath.empty()) return;

            const Sierra::Path assetsDirectoryPath = applicationFrame.project.GetAssetDirectoryPath();

            const TextureSerializeWizardCreateInfo createInfo
            {
                .platformContext = applicationFrame.platformContext,
                .inputFilePath = &filePath.front(),
                .outputDirectoryPath = &assetsDirectoryPath
            };

            std::unique_ptr<Modal> modal = std::make_unique<TextureSerializeWizard>(createInfo);
            editorFrame.modalManager.PushModal(std::move(modal));
        }

        void SerializeModel(const ApplicationFrame& applicationFrame, const EditorFrame& editorFrame)
        {
            const std::vector<Sierra::Path> filePath = applicationFrame.platformContext.OpenPathSelectionDialog({ .allowedFileExtensions = ModelSerializeWizard::INPUT_FILE_EXTENSIONS });
            if (filePath.empty()) return;

            // TODO: Figure out a way to pass path views
            const Sierra::Path assetsDirectoryPath = applicationFrame.project.GetAssetDirectoryPath();

            const ModelSerializeWizardCreateInfo createInfo
            {
                .inputFilePath = &filePath.front(),
                .outputDirectoryPath = &assetsDirectoryPath
            };

            std::unique_ptr<Modal> modal = std::make_unique<ModelSerializeWizard>(createInfo);
            editorFrame.modalManager.PushModal(std::move(modal));
        }

        void SerializeShader(const ApplicationFrame& applicationFrame, const EditorFrame& editorFrame)
        {
            const std::vector<Sierra::Path> filePath = applicationFrame.platformContext.OpenPathSelectionDialog({ .allowedFileExtensions = ShaderSerializeWizard::INPUT_FILE_EXTENSIONS });
            if (filePath.empty()) return;

            const Sierra::Path assetsDirectoryPath = applicationFrame.project.GetAssetDirectoryPath();

            const ShaderSerializeWizardCreateInfo createInfo
            {
                .platformContext = applicationFrame.platformContext,
                .inputFilePath = &filePath.front(),
                .outputDirectoryPath = &assetsDirectoryPath
            };

            std::unique_ptr<Modal> modal = std::make_unique<ShaderSerializeWizard>(createInfo);
            editorFrame.modalManager.PushModal(std::move(modal));
        }

        void SerializeScene(const ApplicationFrame& applicationFrame, const EditorFrame& editorFrame)
        {
            const Sierra::Path assetsDirectoryPath = applicationFrame.project.GetAssetDirectoryPath();

            if (editorFrame.scene == nullptr)
            {
                APP_WARNING("Cannot serialize scene, as none is currently loaded");
                return;
            }

            const SceneSerializeWizardCreateInfo createInfo
            {
                .platformContext = applicationFrame.platformContext,
                .outputDirectoryPath = &assetsDirectoryPath,
                .scene = *editorFrame.scene
            };

            std::unique_ptr<Modal> modal = std::make_unique<SceneSerializeWizard>(createInfo);
            editorFrame.modalManager.PushModal(std::move(modal));
        }

        void ImportScene(const ApplicationFrame& applicationFrame, const EditorFrame&)
        {
            constexpr std::array INPUT_FILE_EXTENSIONS = { SceneSerializeWizard::OUTPUT_FILE_EXTENSION };
            const std::vector<Sierra::Path> filePaths = applicationFrame.platformContext.OpenPathSelectionDialog({ .allowDirectories = false, .allowedFileExtensions = INPUT_FILE_EXTENSIONS });
            if (filePaths.empty()) return;

            const Sierra::Path& sceneFilePath = filePaths.front();
            const Sierra::FileManager& fileManager = applicationFrame.platformContext.GetFileManager();

            SerializedScene serializedScene = { };
            const auto blobFilePath = Sierra::Path(sceneFilePath).ChangeExtension(AssetSerializeWizard::BLOB_OUTPUT_FILE_EXTENSION);
            if (fileManager.ReadFile(sceneFilePath, serializedScene.data) != Sierra::FileResult::Success || fileManager.ReadFile(blobFilePath, serializedScene.blob) != Sierra::FileResult::Success)
            {
                APP_WARNING("Could not read scene [{0}]", sceneFilePath.GetString());
                return;
            }

            Sierra::ReadStream blob(serializedScene.blob);
            const AutoSceneImporter importer(serializedScene.data, blob);

            const std::optional<ImportedScene> importedScene = importer.Import({ .arenaAllocator = applicationFrame.assetManager.GetArenaAllocator() });
            if (!importedScene.has_value())
            {
                APP_WARNING("Could not import scene [{0}]", sceneFilePath.GetString());
                return;
            }

            // TODO:
        }

        void CreateShape(const ApplicationFrame& applicationFrame, Scene& scene, const ShapeType type, const std::string_view name)
        {
            const EntityID entity = scene.CreateEntity(name);
            scene.AddEntityComponent<ShapeRenderer>(entity).SetType(type, applicationFrame.assetManager.GetArenaAllocator());
        }

        void DrawEntityMenu(const ApplicationFrame& applicationFrame, const EditorFrame& editorFrame)
        {
            if (!ImGui::BeginMenu("Entity"))
                return;

            if (ImGui::BeginMenu("Create Shape", editorFrame.scene != nullptr))
            {
                constexpr std::array SHAPES
                {
                    std::pair { ShapeType::Cube, "Cube" },
                    std::pair { ShapeType::Plane, "Plane" },
                    std::pair { ShapeType::Sphere, "Sphere" },
                    std::pair { ShapeType::Cylinder, "Cylinder" },
                    std::pair { ShapeType::Torus, "Torus" }
                };

                for (const auto& [type, name] : SHAPES)
                {
                    if (ImGui::MenuItem(name)) CreateShape(applicationFrame, *editorFrame.scene, type, name);
                }

                ImGui::EndMenu();
            }

            ImGui::EndMenu();
        }

        void DrawFileMenu(const ApplicationFrame& applicationFrame, const EditorFrame& editorFrame)
        {
            if (!ImGui::BeginMenu("File"))
                return;

            if (ImGui::BeginMenu("Serialize"))
            {
                if (ImGui::MenuItem("Texture"))
                {
                    SerializeTexture(applicationFrame, editorFrame);
                }
                if (ImGui::MenuItem("Material"))
                {
                    SerializeMaterial(applicationFrame, editorFrame);
                }
                if (ImGui::MenuItem("Model"))
                {
                    SerializeModel(applicationFrame, editorFrame);
                }
                if (ImGui::MenuItem("Shader"))
                {
                    SerializeShader(applicationFrame, editorFrame);
                }
                if (ImGui::MenuItem("Scene"))
                {
                    SerializeScene(applicationFrame, editorFrame);
                }

                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Import"))
            {
                if (ImGui::MenuItem("Scene"))
                {
                    ImportScene(applicationFrame, editorFrame);
                }

                ImGui::EndMenu();
            }

            ImGui::EndMenu();
        }
    }

    /* --- POLLING METHODS --- */

    void MenuPanel::Draw(const ApplicationFrame& applicationFrame, const EditorFrame& editorFrame)
    {
        if (ImGui::BeginMenuBar())
        {
            DrawFileMenu(applicationFrame, editorFrame);
            DrawEntityMenu(applicationFrame, editorFrame);
            ImGui::EndMenuBar();
        }
    }

}