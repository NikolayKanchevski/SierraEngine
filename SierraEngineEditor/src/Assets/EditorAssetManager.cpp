//
// Created by Nikolay Kanchevski on 9.10.25.
//

#include "EditorAssetManager.h"

#include <SierraEngine/src/Scene/Components/MeshRenderer.h>

#include "../Editor/Wizards/Assets/MaterialSerializeWizard.h"
#include "../Editor/Wizards/Assets/ModelSerializeWizard.h"
#include "../Editor/Wizards/Assets/SceneSerializeWizard.h"
#include "../Editor/Wizards/Assets/ShaderSerializeWizard.h"
#include "../Editor/Wizards/Assets/TextureSerializeWizard.h"
#include "Materials/Importers/AutoMaterialImporter.h"
#include "Meshes/Importers/AutoMeshImporter.h"
#include "Models/Importers/AutoModelImporter.h"
#include "Scenes/Importers/AutoSceneImporter.h"
#include "Shaders/Importers/AutoShaderImporter.h"
#include "Textures/Importers/AutoTextureImporter.h"
#include "../Rendering/Primitives/PrimitiveGenerator.h"

namespace SierraEngine
{

    namespace
    {
        [[nodiscard]] AssetType ExtensionToAssetType(const std::string_view extension) noexcept
        {
            if (extension == TextureSerializeWizard::OUTPUT_FILE_EXTENSION)   return AssetType::Texture;
            if (extension == MaterialSerializeWizard::OUTPUT_FILE_EXTENSION)  return AssetType::Material;
            if (extension == ModelSerializeWizard::MESH_OUTPUT_FILE_EXTENSION) return AssetType::Mesh;
            if (extension == ModelSerializeWizard::OUTPUT_FILE_EXTENSION)     return AssetType::Model;
            if (extension == SceneSerializeWizard::OUTPUT_FILE_EXTENSION)     return AssetType::Scene;
            if (extension == ShaderSerializeWizard::OUTPUT_FILE_EXTENSION)    return AssetType::Shader;

            return AssetType::Unknown;
        }

        [[nodiscard]] std::string_view AssetTypeToString(const AssetType type) noexcept
        {
            switch (type)
            {
                case AssetType::Unknown:    break;
                case AssetType::Texture:    return "Texture";
                case AssetType::Material:   return "Material";
                case AssetType::Mesh:       return "Mesh";
                case AssetType::Model:      return "Model";
                case AssetType::Scene:      return "Scene";
                case AssetType::Shader:     return "Shader";
            }

            return "Unknown";
        }

        [[nodiscard]] std::string_view ShaderTypeToString(const Sierra::ShaderType shaderType) noexcept
        {
            if (shaderType == Sierra::ShaderType::Vertex) return "Vertex";
            if (shaderType == Sierra::ShaderType::Fragment) return "Fragment";
            if (shaderType == Sierra::ShaderType::Compute) return "Compute";

            return "Undefined";
        }

        [[nodiscard]] bool ReadAsset(const Sierra::FileManager& fileManager, const Sierra::Path& assetFilePath, SerializedAssetData& outData, std::unique_ptr<Sierra::FileStream>& outBlob)
        {
            std::unique_ptr<Sierra::FileStream> data = nullptr;
            if (fileManager.OpenFileStream({ .filePath = assetFilePath, .access = Sierra::StreamAccess::ReadOnly }, data) != Sierra::PathResult::Success)
            {
                APP_WARNING("Could not read asset at [{0}]", assetFilePath.GetString());
                return false;
            }

            if (data->ReadAll(outData) != Sierra::StreamResult::Success)
            {
                APP_WARNING("Could not read asset data at [{0}]", assetFilePath.GetString());
                return false;
            }

            // Importers deduce the format of an asset from the header within its blob, so it is opened even when only its data is needed
            const Sierra::Path blobFilePath = Sierra::Path(assetFilePath).ChangeExtension(AssetSerializeWizard::BLOB_OUTPUT_FILE_EXTENSION);
            if (fileManager.OpenFileStream({ .filePath = blobFilePath, .access = Sierra::StreamAccess::ReadOnly }, outBlob) != Sierra::PathResult::Success)
            {
                APP_WARNING("Could not load asset blob at [{0}]", blobFilePath.GetString());
                return false;
            }

            return true;
        }

        // Keep HDR textures in a floating-point format, compressed to BC6H if device can sample it
        [[nodiscard]] Sierra::ImageFormat GetTextureImportFormat(const Sierra::Device& device, const TextureProperties& properties) noexcept
        {
            // Albedo textures hold sRGB-encoded colors, which sampling decodes to linear ones, as lighting expects, while other types hold plain data
            if (!Sierra::IsImageFormatFloatingPoint(properties.format)) return properties.type == TextureType::Albedo ? Sierra::ImageFormat::R8G8B8A8_SRGB : Sierra::ImageFormat::R8G8B8A8_UNorm;
            if (properties.compression == TextureCompression::BasisUniversal && device.IsImageFormatSupported(Sierra::ImageFormat::BC6_HDR_RGB_UFloat, TextureAsset::IMAGE_USAGE)) return Sierra::ImageFormat::BC6_HDR_RGB_UFloat;

            return Sierra::ImageFormat::R16G16B16A16_Float;
        }

        template<typename Importer>
        [[nodiscard]] bool IndexAsset(const SerializedAssetData& data, Sierra::Stream& blob, AssetID& outID, AssetMetadata& outMetadata)
        {
            const Importer importer = Importer(data, blob);

            const auto ID = importer.ImportID();
            if (!ID.has_value()) return false;

            outID = ID->GetValue();
            outMetadata = importer.ImportMetadata().value_or(AssetMetadata());
            return true;
        }

        template<typename Importer, typename... ImportInfo>
        [[nodiscard]] auto ImportAssetFile(const Sierra::FileManager& fileManager, const Sierra::Path& filePath, const ImportInfo&... importInfo) -> decltype(std::declval<const Importer&>().Import(importInfo...))
        {
            SerializedAssetData data = { };
            std::unique_ptr<Sierra::FileStream> blob = nullptr;
            if (!ReadAsset(fileManager, filePath, data, blob)) return std::nullopt;

            const Importer importer = Importer(data, *blob);
            return importer.Import(importInfo...);
        }

        [[nodiscard]] std::unordered_map<AssetID, AssetFile> IndexAssetFiles(const Sierra::FileManager& fileManager, const Sierra::Path& rootPath)
        {
            std::unordered_map<AssetID, AssetFile> assetFiles = { };
            fileManager.EnumeratePaths(rootPath, [&fileManager, &assetFiles](const Sierra::Path& filePath) -> bool
            {
                const AssetType type = ExtensionToAssetType(filePath.GetExtension());
                if (type == AssetType::Unknown) return false;

                SerializedAssetData data = { };
                std::unique_ptr<Sierra::FileStream> blob = nullptr;
                if (!ReadAsset(fileManager, filePath, data, blob)) return false;

                AssetID ID = 0;
                AssetFile assetFile = { .filePath = filePath, .type = type };

                bool indexed = false;
                switch (type)
                {
                    case AssetType::Unknown:    break;
                    case AssetType::Texture:    indexed = IndexAsset<AutoTextureImporter>(data, *blob, ID, assetFile.metadata); break;
                    case AssetType::Material:   indexed = IndexAsset<AutoMaterialImporter>(data, *blob, ID, assetFile.metadata); break;
                    case AssetType::Mesh:       indexed = IndexAsset<AutoMeshImporter>(data, *blob, ID, assetFile.metadata); break;
                    case AssetType::Model:      indexed = IndexAsset<AutoModelImporter>(data, *blob, ID, assetFile.metadata); break;
                    case AssetType::Scene:      indexed = IndexAsset<AutoSceneImporter>(data, *blob, ID, assetFile.metadata); break;
                    case AssetType::Shader:     indexed = IndexAsset<AutoShaderImporter>(data, *blob, ID, assetFile.metadata); break;
                }
                if (!indexed) return false;

                // Copies of an asset file share its ID, so only the first one found is kept
                if (const auto [iterator, inserted] = assetFiles.try_emplace(ID, std::move(assetFile)); !inserted)
                {
                    APP_WARNING("Skipped asset at [{0}], as its ID [{1}] is already taken by asset at [{2}]", filePath.GetString(), ID, iterator->second.filePath.GetString());
                }

                return false;
            });

            return assetFiles;
        }
    }

    /* --- CONSTRUCTORS --- */

    EditorAssetManager::EditorAssetManager(const EditorAssetManagerCreateInfo& createInfo)
        : device(&createInfo.device), fileManager(&createInfo.fileManager), project(&createInfo.project),
          arenaAllocator({ .device = createInfo.device })
    {
        ReloadAssetFiles();

        // Primitives are generated rather than imported, so they are registered under their fixed IDs up front
        for (const auto& [ID, mesh] : std::initializer_list<std::pair<MeshID, Mesh>> { // TODO: Store as meshes
            { PrimitiveMeshID::PLANE, PrimitiveGenerator::GeneratePlane() },
            { PrimitiveMeshID::CUBE, PrimitiveGenerator::GenerateCube() },
            { PrimitiveMeshID::SPHERE, PrimitiveGenerator::GenerateSphere() },
            { PrimitiveMeshID::CYLINDER, PrimitiveGenerator::GenerateCylinder() },
            { PrimitiveMeshID::TORUS, PrimitiveGenerator::GenerateTorus() }
        })
        {
            meshes.try_emplace(ID, MeshAssetCreateInfo { .arenaAllocator = arenaAllocator, .vertices = mesh.vertices, .indices = mesh.indices });
        }

        for (size i = 0; i < samplers.size(); i++)
        {
            samplers[i] = device->CreateSampler({
                .name = SR_FORMAT("Pre-Allocated Sampler [{0}]", i),
                .magFilter = static_cast<Sierra::SamplerFilter>(i),
                .minFilter = static_cast<Sierra::SamplerFilter>(i)
            });
        }
    }

    /* --- POLLING METHODS --- */

    void EditorAssetManager::Update(const CommandFrame& commandFrame)
    {
        // Upload textures imported since last update, keeping ones already uploaded, as frames in flight may still be sampling them
        for (ImportedTexture& texture : pendingTextures)
        {
            if (!device->IsImageFormatSupported(texture.properties.format, Sierra::ImageUsage::Sample))
            {
                APP_WARNING("Cannot create texture [{0}], as its format is not supported by device [{1}]", texture.metadata.name, device->GetName());
                continue;
            }

            const TextureID ID = texture.ID;
            textures.try_emplace(ID, TextureAssetCreateInfo {
                .device = commandFrame.device,
                .commandBuffer = commandFrame.commandBuffer,
                .destructionScheduler = commandFrame.destructionScheduler,
                .name = !texture.metadata.name.empty() ? texture.metadata.name : "Unnamed Texture",
                .properties = std::move(texture.properties),
                .buffer = std::move(texture.buffer)
            });
        }
        pendingTextures.clear();

        // Upload geometry of meshes imported since last update
        arenaAllocator.Update(commandFrame);
    }

    void EditorAssetManager::ReloadAssetFiles()
    {
        assetFiles = IndexAssetFiles(*fileManager, project->GetAssetDirectoryPath());
    }

    bool EditorAssetManager::ImportAsset(const AssetID ID)
    {
        const AssetFile* assetFile = GetAssetFile(ID);
        if (assetFile == nullptr)
        {
            APP_WARNING("Cannot import asset [{0}], as it could not be found within project", ID);
            return false;
        }

        switch (assetFile->type)
        {
            case AssetType::Unknown:  break;
            case AssetType::Texture:  return ImportTexture(TextureID(ID));
            case AssetType::Material: return ImportMaterial(MaterialID(ID));
            case AssetType::Mesh:     return ImportMesh(MeshID(ID));
            case AssetType::Model:    return ImportModel(ModelID(ID));
            case AssetType::Scene:    return ImportScene(SceneID(ID));
            case AssetType::Shader:   return ImportShader(ShaderID(ID));
        }

        return false;
    }

    bool EditorAssetManager::ImportTexture(const TextureID ID)
    {
        // Textures shared between materials and models are only imported once
        if (textures.contains(ID) || std::ranges::find(pendingTextures, ID, &ImportedTexture::ID) != pendingTextures.end()) return true;

        const std::optional<Sierra::Path> filePath = GetAssetFilePath(ID.GetValue(), AssetType::Texture);
        return filePath.has_value() && ImportTexture(*filePath);
    }

    bool EditorAssetManager::ImportTexture(const Sierra::Path& filePath)
    {
        if (filePath.GetExtension() != TextureSerializeWizard::OUTPUT_FILE_EXTENSION)
            return false;

        SerializedAssetData data = { };
        std::unique_ptr<Sierra::FileStream> blob = nullptr;
        if (!ReadAsset(*fileManager, filePath, data, blob)) return false;

        // Format to import in depends on the one texture was stored in
        const AutoTextureImporter importer = AutoTextureImporter(data, *blob);
        const std::optional<TextureProperties> properties = importer.ImportProperties();
        if (!properties.has_value()) return false;

        std::optional<ImportedTexture> importedTexture = importer.Import({ .format = GetTextureImportFormat(*device, *properties) });
        return importedTexture.has_value() && ImportTexture(std::move(*importedTexture));
    }

    bool EditorAssetManager::ImportTexture(ImportedTexture&& texture)
    {
        // Image is created on next update, as uploading it needs a command buffer
        pendingTextures.push_back(std::move(texture));
        return true;
    }

    bool EditorAssetManager::ImportMaterial(const MaterialID ID)
    {
        // Materials shared between models are only imported once
        if (materials.contains(ID)) return true;

        const std::optional<Sierra::Path> filePath = GetAssetFilePath(ID.GetValue(), AssetType::Material);
        return filePath.has_value() && ImportMaterial(*filePath);
    }

    bool EditorAssetManager::ImportMaterial(const Sierra::Path& filePath)
    {
        if (filePath.GetExtension() != MaterialSerializeWizard::OUTPUT_FILE_EXTENSION)
            return false;

        std::optional<ImportedMaterial> importedMaterial = ImportAssetFile<AutoMaterialImporter>(*fileManager, filePath);
        return importedMaterial.has_value() && ImportMaterial(std::move(*importedMaterial));
    }

    bool EditorAssetManager::ImportMaterial(ImportedMaterial&& importedMaterial)
    {
        // Import textures of material, skipping slots it has none in, as material can still be drawn without those which fail
        for (const std::optional textureID : {
            importedMaterial.settings.albedo.texture,
            importedMaterial.settings.specular.texture,
            importedMaterial.settings.normal.texture
        })
        {
            if (!textureID.has_value())
                continue;

            if (!ImportTexture(*textureID))
                APP_WARNING("Could not import texture [{0}] of material [{1}]", textureID->GetValue(), importedMaterial.metadata.name);
        }

        const auto [iterator, inserted] = materials.try_emplace(importedMaterial.ID, MaterialAssetCreateInfo { .settings = std::move(importedMaterial.settings) });
        return inserted;
    }

    bool EditorAssetManager::ImportMesh(const MeshID ID)
    {
        // Meshes shared between models and scenes are only imported once
        if (meshes.contains(ID)) return true;

        const std::optional<Sierra::Path> filePath = GetAssetFilePath(ID.GetValue(), AssetType::Mesh);
        return filePath.has_value() && ImportMesh(*filePath);
    }

    bool EditorAssetManager::ImportMesh(const Sierra::Path& filePath)
    {
        if (filePath.GetExtension() != ModelSerializeWizard::MESH_OUTPUT_FILE_EXTENSION)
            return false;

        std::optional<ImportedMesh> importedMesh = ImportAssetFile<AutoMeshImporter>(*fileManager, filePath);
        return importedMesh.has_value() && ImportMesh(std::move(*importedMesh));
    }

    bool EditorAssetManager::ImportMesh(ImportedMesh&& mesh)
    {
        const auto [iterator, inserted] = meshes.try_emplace(mesh.ID, MeshAssetCreateInfo { .arenaAllocator = arenaAllocator, .vertices = mesh.vertices, .indices = mesh.indices });
        return inserted;
    }

    bool EditorAssetManager::ImportModel(const ModelID ID)
    {
        if (models.contains(ID)) return true;

        const std::optional<Sierra::Path> filePath = GetAssetFilePath(ID.GetValue(), AssetType::Model);
        return filePath.has_value() && ImportModel(*filePath);
    }

    bool EditorAssetManager::ImportModel(const Sierra::Path& filePath)
    {
        if (filePath.GetExtension() != ModelSerializeWizard::OUTPUT_FILE_EXTENSION)
            return false;

        std::optional<ImportedModel> importedModel = ImportAssetFile<AutoModelImporter>(*fileManager, filePath);
        return importedModel.has_value() && ImportModel(std::move(*importedModel));
    }

    bool EditorAssetManager::ImportModel(ImportedModel&& model)
    {
        // Import meshes, materials and textures of model, so it is drawn as intended as soon as it is spawned
        for (const ModelMeshReference& mesh : model.properties.meshes)
        {
            if (!ImportMesh(mesh.mesh)) APP_WARNING("Could not import mesh [{0}] of model [{1}]", mesh.mesh.GetValue(), model.metadata.name);
        }

        for (const MaterialID materialID : model.properties.materials)
        {
            if (!ImportMaterial(materialID)) APP_WARNING("Could not import material [{0}] of model [{1}]", materialID.GetValue(), model.metadata.name);
        }

        for (const TextureID textureID : model.properties.textures)
        {
            if (!ImportTexture(textureID)) APP_WARNING("Could not import texture [{0}] of model [{1}]", textureID.GetValue(), model.metadata.name);
        }

        const auto [iterator, inserted] = models.try_emplace(model.ID, ModelAssetCreateInfo { .properties = std::move(model.properties) });
        return inserted;
    }

    bool EditorAssetManager::ImportScene(const SceneID ID)
    {
        const std::optional<Sierra::Path> filePath = GetAssetFilePath(ID.GetValue(), AssetType::Scene);
        return filePath.has_value() && ImportScene(*filePath);
    }

    bool EditorAssetManager::ImportScene(const Sierra::Path& filePath)
    {
        if (filePath.GetExtension() != SceneSerializeWizard::OUTPUT_FILE_EXTENSION)
            return false;

        std::optional<ImportedScene> importedScene = ImportAssetFile<AutoSceneImporter>(*fileManager, filePath);
        return importedScene.has_value() && ImportScene(std::move(*importedScene));
    }

    bool EditorAssetManager::ImportScene(ImportedScene&& scene)
    {
        // Import what mesh renderers of scene draw, so they can be drawn right away
        std::vector<MeshID> meshIDs = { };
        std::vector<MaterialID> materialIDs = { };
        const Scene::ComponentCallback<const MeshRenderer> CollectDependencies = [&meshIDs, &materialIDs](const MeshRenderer& meshRenderer) -> bool
        {
            meshIDs.push_back(meshRenderer.GetMesh());
            if (const std::optional<MaterialID> material = meshRenderer.GetMaterial(); material.has_value()) materialIDs.push_back(*material);
            return false;
        };
        scene.scene.ForEachComponent(CollectDependencies);

        for (const MeshID meshID : meshIDs)
        {
            if (!ImportMesh(meshID)) APP_WARNING("Could not import mesh [{0}] of scene [{1}]", meshID.GetValue(), scene.metadata.name);
        }

        for (const MaterialID materialID : materialIDs)
        {
            if (!ImportMaterial(materialID)) APP_WARNING("Could not import material [{0}] of scene [{1}]", materialID.GetValue(), scene.metadata.name);
        }

        scenes[scene.ID] = std::move(scene);
        return true;
    }

    bool EditorAssetManager::ImportShader(const ShaderID ID)
    {
        const std::optional<Sierra::Path> filePath = GetAssetFilePath(ID.GetValue(), AssetType::Shader);
        return filePath.has_value() && ImportShader(*filePath);
    }

    bool EditorAssetManager::ImportShader(const Sierra::Path& filePath)
    {
        if (filePath.GetExtension() != ShaderSerializeWizard::OUTPUT_FILE_EXTENSION)
            return false;

        std::optional<ImportedShader> importedShader = ImportAssetFile<AutoShaderImporter>(*fileManager, filePath, ShaderImportInfo { .backendType = device->GetBackendType() });
        return importedShader.has_value() && ImportShader(std::move(*importedShader));
    }

    bool EditorAssetManager::ImportShader(ImportedShader&& shader)
    {
        const auto [iterator, inserted] = shaders.try_emplace(shader.ID, ShaderAssetCreateInfo {
            .device = *device,
            .name = shader.metadata.name,
            .properties = shader.properties,
            .backendType = shader.backendType,
            .buffer = shader.buffer
        });
        return inserted;
    }

    /* --- GETTER METHODS --- */

    const AssetMetadata* EditorAssetManager::GetMetadata(const AssetID ID) const noexcept
    {
        const auto iterator = assetFiles.find(ID);
        return iterator != assetFiles.end() ? &iterator->second.metadata : nullptr;
    }

    const TextureAsset* EditorAssetManager::GetTexture(const TextureID ID) const noexcept
    {
        const auto iterator = textures.find(ID);
        return iterator != textures.end() ? &iterator->second : nullptr;
    }

    const MaterialAsset* EditorAssetManager::GetMaterial(const MaterialID ID) const noexcept
    {
        const auto iterator = materials.find(ID);
        return iterator != materials.end() ? &iterator->second : nullptr;
    }

    const MeshAsset* EditorAssetManager::GetMesh(const MeshID ID) const noexcept
    {
        const auto iterator = meshes.find(ID);
        return iterator != meshes.end() ? &iterator->second : nullptr;
    }

    const ModelAsset* EditorAssetManager::GetModel(const ModelID ID) const noexcept
    {
        const auto iterator = models.find(ID);
        return iterator != models.end() ? &iterator->second : nullptr;
    }

    const ShaderAsset* EditorAssetManager::GetShader(const ShaderID ID) const noexcept
    {
        const auto iterator = shaders.find(ID);
        return iterator != shaders.end() ? &iterator->second : nullptr;
    }

    Sierra::SamplerID EditorAssetManager::GetSampler(const TextureID textureID) const noexcept
    {
        const TextureAsset* texture = GetTexture(textureID);
        if (texture == nullptr) return samplers[0]->GetID();

        const size index = static_cast<uint8>(texture->GetSettings().filter);
        return samplers[index]->GetID();
    }

    Scene* EditorAssetManager::GetScene(const SceneID ID)
    {
        auto iterator = scenes.find(ID);
        if (iterator == scenes.end())
        {
            if (!ImportScene(ID))
                return nullptr;

            // Scene file may have been given another ID since it was indexed
            iterator = scenes.find(ID);
            if (iterator == scenes.end())
                return nullptr;
        }

        return &iterator->second.scene;
    }

    /* --- PRIVATE METHODS --- */

    AssetFile* EditorAssetManager::GetAssetFile(const AssetID ID)
    {
        auto iterator = assetFiles.find(ID);
        if (iterator == assetFiles.end())
        {
            // Asset may have been created since files were last indexed
            ReloadAssetFiles();

            iterator = assetFiles.find(ID);
            if (iterator == assetFiles.end())
            {
                return nullptr;
            }
        }

        return &iterator->second;
    }

    std::optional<Sierra::Path> EditorAssetManager::GetAssetFilePath(const AssetID ID, const AssetType type)
    {
        const AssetFile* assetFile = GetAssetFile(ID);
        if (assetFile == nullptr)
        {
            APP_WARNING("Cannot import [{0}] asset [{1}], as it could not be found within project", AssetTypeToString(type), ID);
            return std::nullopt;
        }

        if (assetFile->type != type)
        {
            APP_WARNING("Cannot import [{0}] asset [{1}], as it is a [{2}] asset", AssetTypeToString(type), ID, AssetTypeToString(assetFile->type));
            return std::nullopt;
        }

        // Path is copied, as importing may index asset files again
        return assetFile->filePath;
    }

}
