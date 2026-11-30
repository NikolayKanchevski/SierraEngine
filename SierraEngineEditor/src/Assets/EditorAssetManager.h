//
// Created by Nikolay Kanchevski on 9.10.25.
//

#pragma once

#include "../Core/ApplicationFrame.h"

namespace SierraEngine
{

    struct EditorAssetManagerCreateInfo
    {
        const Sierra::Device& device;
        const Sierra::FileManager& fileManager;
    };

    class EditorAssetManager final : public AssetManager
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit EditorAssetManager(const EditorAssetManagerCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Update(const DrawFrame& drawFrame) override;

        [[nodiscard]] bool ImportTexture(const Sierra::Path& filePath);
        [[nodiscard]] bool ImportTexture(ImportedTexture&& texture) override;

        [[nodiscard]] bool ImportMaterial(const Sierra::Path& filePath);
        [[nodiscard]] bool ImportMaterial(ImportedMaterial&& material) override;

        [[nodiscard]] bool ImportModel(const Sierra::Path& filePath);
        [[nodiscard]] bool ImportModel(ImportedModel&& model) override;

        [[nodiscard]] bool ImportScene(const Sierra::Path& filePath);
        [[nodiscard]] bool ImportScene(ImportedScene&& scene) override;

        [[nodiscard]] bool ImportShader(const Sierra::Path& filePath);
        [[nodiscard]] bool ImportShader(ImportedShader&& shader) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] Scene* GetScene(SceneID ID) noexcept;

        [[nodiscard]] const Sierra::Shader* GetShader(ShaderID ID, Sierra::ShaderType entryPointType) const noexcept;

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

        std::unordered_map<TextureID::ValueType, ImportedTexture> textures = { };
        std::unordered_map<MaterialID::ValueType, ImportedMaterial> materials = { };
        std::unordered_map<ModelID::ValueType, ImportedModel> models = { };
        std::unordered_map<SceneID::ValueType, ImportedScene> scenes = { };

        struct ShaderEntryPointCache
        {
            Sierra::ShaderType type = Sierra::ShaderType::Undefined;
            std::unique_ptr<Sierra::Shader> shader = nullptr;
        };

        struct ShaderCache
        {
            AssetMetadata metadata = { };
            std::vector<ShaderEntryPointCache> entryPoints = { };
        };
        std::unordered_map<ShaderID::ValueType, ShaderCache> shaders = { };

        [[nodiscard]] bool ReadAsset(const Sierra::Path& assetFilePath, AssetHeader& outHeader, SerializedAsset& outAsset) const;


    };
}
