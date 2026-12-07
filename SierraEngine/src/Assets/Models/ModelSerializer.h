//
// Created by Nikolay Kanchevski on 30.12.24.
//

#pragma once

#include "../AssetSerializer.h"

#include "ModelLoader.h"
#include "../AssetMetadata.h"

#include "../Meshes/MeshSerializer.h"
#include "../Textures/TextureSerializer.h"
#include "../Materials/MaterialSerializer.h"

namespace SierraEngine
{

    struct ModelSettings
    {

    };

    struct ModelSerializeInfo
    {
        AssetMetadata metadata = { };
        ModelSettings settings = { };

        TextureCompressionSettings textureCompressionSettings = { };
        MeshCompressionSettings meshCompressionSettings = { };
        const MeshOptimizer* meshOptimizer = nullptr;

        const LoadedModel& model;
    };

    using SerializedModel = SerializedAsset;

    struct SerializedModelMeshDependency
    {
        MeshID ID = { };
        std::string name = { };
        SerializedMesh mesh = { };
    };

    struct SerializedModelTextureDependency
    {
        TextureID ID = { };
        std::string name = { };
        SerializedTexture texture = { };
    };

    struct SerializedModelMaterialDependency
    {
        MaterialID ID = { };
        std::string name = { };
        SerializedMaterial material = { };
    };

    struct SerializedModelDependencies
    {
        std::vector<std::optional<SerializedModelMeshDependency>> meshes = { };
        std::vector<std::optional<SerializedModelTextureDependency>> textures = { };
        std::vector<std::optional<SerializedModelMaterialDependency>> materials = { };
    };

    class SIERRA_ENGINE_API ModelSerializer : public virtual AssetSerializer
    {
    public:
        /* --- CONSTANTS METHODS --- */
        constexpr static AssetTypeSignature TYPE_SIGNATURE = { 'M', 'D' };

        /* --- POLLING METHODS --- */
        [[nodiscard]] virtual std::optional<SerializedModel> Serialize(const ModelSerializeInfo& serializeInfo, SerializedModelDependencies& outDependencies, ModelID& outID) const = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetTypeSignature GetTypeSignature() const noexcept override { return TYPE_SIGNATURE; }

        /* --- COPY SEMANTICS --- */
        ModelSerializer(const ModelSerializer&) = delete;
        ModelSerializer& operator=(const ModelSerializer&) = delete;

        /* --- DESTRUCTOR --- */
        ~ModelSerializer() noexcept override = default;

    protected:
        /* --- CONSTRUCTORS --- */
        ModelSerializer() noexcept = default;

        /* --- MOVE SEMANTICS --- */
        ModelSerializer(ModelSerializer&&) noexcept = default;
        ModelSerializer& operator=(ModelSerializer&&) noexcept = default;

    };

}