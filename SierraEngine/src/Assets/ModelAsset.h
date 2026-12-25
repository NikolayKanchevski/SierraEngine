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
        const ModelSettings& settings = { };
        const ModelProperties& properties;
    };

    class SIERRA_ENGINE_API ModelAsset final : public Asset
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit ModelAsset(const ModelAssetCreateInfo& createInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::span<const ModelNode> GetNodes() const { return nodes; }
        [[nodiscard]] std::span<const ModelMeshReference> GetMeshes() const { return meshes; }

        [[nodiscard]] AssetType GetType() const override { return AssetType::Model; }

    private:
        std::vector<ModelNode> nodes = { };
        std::vector<ModelMeshReference> meshes = { };

    };
}
