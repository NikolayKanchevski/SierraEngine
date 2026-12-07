//
// Created by Nikolay Kanchevski on 12.4.26.
//

#pragma once

#include "Asset.h"

#include "Models/ModelImporter.h"

namespace SierraEngine
{

    struct ModelAssetCreateInfo
    {
        const ModelProperties& properties = { };
    };

    class SIERRA_ENGINE_API ModelAsset final : public Asset
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit ModelAsset(ModelAssetCreateInfo&& createInfo) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::span<const ModelNode> GetNodes() const noexcept { return nodes; }
        [[nodiscard]] std::span<const ModelMeshReference> GetMeshes() const noexcept { return meshes; }

        [[nodiscard]] AssetType GetType() const noexcept override { return AssetType::Model; }

        /* --- COPY SEMANTICS --- */
        ModelAsset(const ModelAsset&) = delete;
        ModelAsset& operator=(const ModelAsset&) = delete;

        /* --- MOVE SEMANTICS --- */
        ModelAsset(ModelAsset&&) noexcept = default;
        ModelAsset& operator=(ModelAsset&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~ModelAsset() noexcept override = default;

    private:
        std::vector<ModelNode> nodes = { };
        std::vector<ModelMeshReference> meshes = { };

    };
}
