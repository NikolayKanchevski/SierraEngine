//
// Created by Nikolay Kanchevski on 9.10.25.
//

#pragma once

#include <SierraEngine/src/Assets/Asset.h>
#include <SierraEngine/src/Assets/TextureAsset.h>
#include <SierraEngine/src/Assets/AssetManager.h>
#include <SierraEngine/src/Assets/Meshes/MeshImporter.h>
#include <SierraEngine/src/Assets/Scenes/SceneImporter.h>
#include <SierraEngine/src/Assets/Shaders/ShaderImporter.h>
#include <SierraEngine/src/Assets/Materials/MaterialImporter.h>

#include "../Core/Project.h"

namespace SierraEngine
{

    struct EditorAssetManagerCreateInfo
    {
        const Sierra::Device& device;
        const Sierra::FileManager& fileManager;

        const Project& project;
    };

    struct AssetFile
    {
        Sierra::Path filePath = { };
        AssetMetadata metadata = { };
        AssetType type = AssetType::Unknown;
    };

    class EditorAssetManager final : public AssetManager
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit EditorAssetManager(const EditorAssetManagerCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Update(const CommandFrame& commandFrame) override;
        void ReloadAssetFiles();

        [[nodiscard]] bool ImportAsset(AssetID ID);

        [[nodiscard]] bool ImportTexture(TextureID ID);
        [[nodiscard]] bool ImportTexture(const Sierra::Path& filePath);
        [[nodiscard]] bool ImportTexture(ImportedTexture&& texture);

        [[nodiscard]] bool ImportMaterial(MaterialID ID);
        [[nodiscard]] bool ImportMaterial(const Sierra::Path& filePath);
        [[nodiscard]] bool ImportMaterial(ImportedMaterial&& importedMaterial);

        [[nodiscard]] bool ImportMesh(MeshID ID);
        [[nodiscard]] bool ImportMesh(const Sierra::Path& filePath);
        [[nodiscard]] bool ImportMesh(ImportedMesh&& mesh);

        [[nodiscard]] bool ImportModel(ModelID ID);
        [[nodiscard]] bool ImportModel(const Sierra::Path& filePath);
        [[nodiscard]] bool ImportModel(ImportedModel&& model);

        [[nodiscard]] bool ImportScene(SceneID ID);
        [[nodiscard]] bool ImportScene(const Sierra::Path& filePath);
        [[nodiscard]] bool ImportScene(ImportedScene&& scene);

        [[nodiscard]] bool ImportShader(ShaderID ID);
        [[nodiscard]] bool ImportShader(const Sierra::Path& filePath);
        [[nodiscard]] bool ImportShader(ImportedShader&& shader);

        /* --- GETTER METHODS --- */
        [[nodiscard]] const AssetMetadata* GetMetadata(AssetID ID) const noexcept override;
        [[nodiscard]] const TextureAsset* GetTexture(TextureID ID) const noexcept override;
        [[nodiscard]] const MaterialAsset* GetMaterial(MaterialID ID) const noexcept override;
        [[nodiscard]] const MeshAsset* GetMesh(MeshID ID) const noexcept override;
        [[nodiscard]] const ModelAsset* GetModel(ModelID ID) const noexcept override;
        [[nodiscard]] const ShaderAsset* GetShader(ShaderID ID) const noexcept override;


        [[nodiscard]] Scene* GetScene(SceneID ID);
        [[nodiscard]] const std::unordered_map<AssetID, AssetFile>& GetAssetFiles() const noexcept { return assetFiles; }

        [[nodiscard]] ArenaAllocator& GetArenaAllocator() noexcept { return arenaAllocator; }
        [[nodiscard]] const ArenaAllocator& GetArenaAllocator() const noexcept override { return arenaAllocator; }
        [[nodiscard]] Sierra::SamplerID GetSampler(TextureID textureID) const noexcept override;

        /* --- COPY SEMANTICS --- */
        EditorAssetManager(const EditorAssetManager &) = delete;
        EditorAssetManager& operator=(const EditorAssetManager &) = delete;

        /* --- MOVE SEMANTICS --- */
        EditorAssetManager(EditorAssetManager &&) noexcept = default;
        EditorAssetManager& operator=(EditorAssetManager &&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~EditorAssetManager() noexcept override = default;

    private:
        const Sierra::Device* device = nullptr;
        const Sierra::FileManager* fileManager = nullptr;
        const Project* project = nullptr;

        // Holds geometry of all meshes, so models and scenes referencing the same mesh share it
        ArenaAllocator arenaAllocator;

        // Samplers are pre-allocated in advance
        std::array<std::unique_ptr<Sierra::Sampler>, 2> samplers = { };

        std::unordered_map<AssetID, AssetFile> assetFiles = { };
        [[nodiscard]] AssetFile* GetAssetFile(AssetID ID);
        [[nodiscard]] std::optional<Sierra::Path> GetAssetFilePath(AssetID ID, AssetType type);

        std::vector<ImportedTexture> pendingTextures = { };
        std::unordered_map<TextureID, TextureAsset> textures = { };

        std::unordered_map<MaterialID, MaterialAsset> materials = { };
        std::unordered_map<MeshID, MeshAsset> meshes = { };
        std::unordered_map<ModelID, ModelAsset> models = { };
        std::unordered_map<SceneID, ImportedScene> scenes = { };
        std::unordered_map<ShaderID, ShaderAsset> shaders = { };

    };
}
