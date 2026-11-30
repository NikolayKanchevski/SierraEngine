//
// Created by Nikolay Kanchevski on 9.10.25.
//

#include "EditorAssetManager.h"

#include "../Editor/Wizards/Assets/MaterialSerializeWizard.h"
#include "../Editor/Wizards/Assets/ModelSerializeWizard.h"
#include "../Editor/Wizards/Assets/SceneSerializeWizard.h"
#include "../Editor/Wizards/Assets/ShaderSerializeWizard.h"
#include "../Editor/Wizards/Assets/TextureSerializeWizard.h"
#include "Materials/Importers/AutoMaterialImporter.h"
#include "Models/Importers/AutoModelImporter.h"
#include "Scenes/Importers/AutoSceneImporter.h"

#include "Textures/Importers/AutoTextureImporter.h"
#include "Shaders/Importers/AutoShaderImporter.h"

namespace SierraEngine
{

    namespace
    {
        [[nodiscard]] std::string_view ShaderTypeToString(const Sierra::ShaderType shaderType) noexcept
        {
            if (shaderType == Sierra::ShaderType::Vertex) return "Vertex";
            if (shaderType == Sierra::ShaderType::Fragment) return "Fragment";
            if (shaderType == Sierra::ShaderType::Compute) return "Compute";

            return "Undefined";
        }
    }


    /* --- CONSTRUCTORS --- */

    EditorAssetManager::EditorAssetManager(const EditorAssetManagerCreateInfo& createInfo)
        : device(&createInfo.device), fileManager(&createInfo.fileManager)
    {

    }

    /* --- POLLING METHODS --- */

    void EditorAssetManager::Update(const DrawFrame& drawFrame)
    {

    }

    bool EditorAssetManager::ImportTexture(const Sierra::Path& filePath)
    {
        if (filePath.GetExtension() != TextureSerializeWizard::OUTPUT_FILE_EXTENSION)
            return false;

        std::optional<ImportedTexture> importedTexture = { };
        {
            AssetHeader header = { };
            SerializedTexture serializedTexture = { };
            if (!ReadAsset(filePath, header, serializedTexture) || header.signature.type != TextureImporter::TYPE_SIGNATURE)
            {
                return false;
            }

            importedTexture = AutoTextureImporter::Import({ .serializedTexture = serializedTexture, .format = Sierra::ImageFormat::R8G8B8A8_UNorm });
        }

        if (!importedTexture.has_value())
            return false;

        return ImportTexture(std::move(*importedTexture));
    }

    bool EditorAssetManager::ImportTexture(ImportedTexture&& texture)
    {
        return false;
    }

    bool EditorAssetManager::ImportMaterial(const Sierra::Path& filePath)
    {
        if (filePath.GetExtension() != MaterialSerializeWizard::OUTPUT_FILE_EXTENSION)
            return false;

        std::optional<ImportedMaterial> importedMaterial = { };
        {
            AssetHeader header = { };
            SerializedMaterial serializedMaterial = { };
            if (!ReadAsset(filePath, header, serializedMaterial) || header.signature.type != MaterialImporter::TYPE_SIGNATURE)
            {
                return false;
            }

            importedMaterial = AutoMaterialImporter::Import({ .serializedMaterial = serializedMaterial });
        }

        if (!importedMaterial.has_value())
            return false;

        return ImportMaterial(std::move(*importedMaterial));
    }

    bool EditorAssetManager::ImportMaterial(ImportedMaterial&& material)
    {
        materials[material.ID.GetValue()] = std::move(material);
        return true;
    }

    bool EditorAssetManager::ImportModel(const Sierra::Path& filePath)
    {
        if (filePath.GetExtension() != ModelSerializeWizard::OUTPUT_FILE_EXTENSION)
            return false;

        std::optional<ImportedModel> importedModel = { };
        {
            AssetHeader header = { };
            SerializedModel serializedModel = { };
            if (!ReadAsset(filePath, header, serializedModel) || header.signature.type != ModelImporter::TYPE_SIGNATURE)
            {
                return false;
            }

            importedModel = AutoModelImporter::Import({ .serializedModel = serializedModel });
        }

        if (!importedModel.has_value())
            return false;

        return ImportModel(std::move(*importedModel));
    }

    bool EditorAssetManager::ImportModel(ImportedModel&& model)
    {
        return false;
    }

    /* --- GETTER METHODS --- */

    bool EditorAssetManager::ImportShader(const Sierra::Path& filePath)
    {
        if (filePath.GetExtension() != ShaderSerializeWizard::OUTPUT_FILE_EXTENSION)
            return false;

        std::optional<ImportedShader> importedShader = { };
        {
            AssetHeader header = { };
            SerializedShader serializedShader = { };
            if (!ReadAsset(filePath, header, serializedShader) || header.signature.type != ShaderImporter::TYPE_SIGNATURE)
            {
                return false;
            }

            importedShader = AutoShaderImporter::Import({ .serializedShader = serializedShader, .backendType = device->GetBackendType() });
        }

        if (!importedShader.has_value())
            return false;

        return ImportShader(std::move(*importedShader));
    }

    bool EditorAssetManager::ImportShader(ImportedShader&& shader)
    {
        ShaderCache cache = { .metadata = std::move(shader.metadata) };
        cache.entryPoints.reserve(shader.properties.entryPoints.size());

        for (const ShaderEntryPointProperties& entryPoint : shader.properties.entryPoints)
        {
            ShaderEntryPointCache entryPointCache = { .type = entryPoint.type };
            entryPointCache.shader = device->CreateShader({
                .name = SR_FORMAT("[{0}] Entry Point of Shader [{1}]", ShaderTypeToString(entryPoint.type), cache.metadata.name),
                .shaderType = entryPoint.type,
                .code = std::span(shader.buffer).subspan(entryPoint.codeOffset, entryPoint.codeMemorySize)
            });

            cache.entryPoints.emplace_back(std::move(entryPointCache));
        }

        shaders[shader.ID.GetValue()] = std::move(cache);
        return true;
    }

    bool EditorAssetManager::ImportScene(const Sierra::Path& filePath)
    {
        if (filePath.GetExtension() != SceneSerializeWizard::OUTPUT_FILE_EXTENSION)
            return false;

        std::optional<ImportedScene> importedScene = { };
        {
            AssetHeader header = { };
            SerializedScene serializedScene = { };
            if (!ReadAsset(filePath, header, serializedScene) || header.signature.type != SceneImporter::TYPE_SIGNATURE)
            {
                return false;
            }

            importedScene = AutoSceneImporter::Import({ .serializedScene = serializedScene });
        }

        if (!importedScene.has_value())
            return false;

        return ImportScene(std::move(*importedScene));
    }

    bool EditorAssetManager::ImportScene(ImportedScene&& scene)
    {
        scenes[scene.ID.GetValue()] = std::move(scene);
        return true;
    }

    /* --- GETTER METHODS --- */

    Scene* EditorAssetManager::GetScene(const SceneID ID) noexcept
    {
        const auto iterator = scenes.find(ID.GetValue());
        if (iterator == scenes.end()) return nullptr;

        return &iterator->second.scene;
    }


    const Sierra::Shader* EditorAssetManager::GetShader(const ShaderID ID, const Sierra::ShaderType entryPointType) const noexcept
    {
        const auto iterator = shaders.find(ID.GetValue());
        if (iterator == shaders.end()) return nullptr;

        for (const ShaderEntryPointCache& entryPoint : iterator->second.entryPoints)
        {
            if (entryPoint.type == entryPointType)
            {
                return entryPoint.shader.get();
            }
        }

        return nullptr;
    }

    /* --- PRIVATE METHODS --- */

    bool EditorAssetManager::ReadAsset(const Sierra::Path& assetFilePath, AssetHeader& outHeader, SerializedAsset& outAsset) const
    {
        std::unique_ptr<Sierra::FileStream> assetStream = nullptr;
        if (fileManager->OpenFileStream({ .filePath = assetFilePath, .access = Sierra::StreamAccess::ReadOnly }, assetStream) != Sierra::PathResult::Success)
        {
            APP_WARNING("Could not read asset at [{0}]", assetFilePath.GetString());
            return false;
        }

        const Sierra::Path blobFilePath = Sierra::Path(assetFilePath).ChangeExtension(AssetSerializeWizard::BLOB_OUTPUT_FILE_EXTENSION);

        std::unique_ptr<Sierra::FileStream> blobStream = nullptr;
        if (fileManager->OpenFileStream({ .filePath = blobFilePath, .access = Sierra::StreamAccess::ReadOnly }, blobStream) != Sierra::PathResult::Success)
        {
            return false;
        }

        if (blobStream->PeekAs(outHeader) != Sierra::StreamResult::Success)
        {
            return false;
        }

        if (assetStream->ReadAll(outAsset.data) != Sierra::StreamResult::Success)
        {
            return false;
        }
        if (blobStream->ReadAll(outAsset.blob) != Sierra::StreamResult::Success)
        {
            return false;
        }

        return true;
    }
}
