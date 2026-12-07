//
// Created by Nikolay Kanchevski on 12.08.25.
//

#pragma once

#include "../AssetImporter.h"

#include "ModelSerializer.h"
#include "../Textures/TextureImporter.h"

namespace SierraEngine
{

    // Mesh asset a model node draws, and the material it is drawn with
    struct ModelMeshReference
    {
        MeshID mesh = { };
        std::optional<MaterialID> material = std::nullopt;
    };

    struct ModelProperties
    {
        std::vector<ModelNode> nodes = { };
        std::vector<ModelMeshReference> meshes = { };

        std::vector<TextureID> textures = { };
        std::vector<MaterialID> materials = { };
    };

    struct ImportedModel
    {
        ModelID ID = { };
        AssetHeader header = { };
        AssetMetadata metadata = { };
        ModelSettings settings = { };

        ModelProperties properties = { };
    };

    class SIERRA_ENGINE_API ModelImporter : public virtual AssetImporter
    {
    public:
        /* --- CONSTANTS METHODS --- */
        constexpr static AssetTypeSignature TYPE_SIGNATURE = { 'M', 'D' };

        /* --- POLLING METHODS --- */
        [[nodiscard]] virtual std::optional<ModelID> ImportID() const = 0;
        [[nodiscard]] virtual std::optional<AssetMetadata> ImportMetadata() const = 0;
        [[nodiscard]] virtual std::optional<ImportedModel> Import(Sierra::Stream& blob) const = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetTypeSignature GetTypeSignature() const noexcept override { return TYPE_SIGNATURE; }

        /* --- COPY SEMANTICS --- */
        ModelImporter(const ModelImporter&) = delete;
        ModelImporter& operator=(const ModelImporter&) = delete;

        /* --- DESTRUCTOR --- */
        ~ModelImporter() noexcept override = default;

    protected:
        /* --- CONSTRUCTORS --- */
        ModelImporter() noexcept = default;

        /* --- MOVE SEMANTICS --- */
        ModelImporter(ModelImporter&&) noexcept = default;
        ModelImporter& operator=(ModelImporter&&) noexcept = default;

    };

}