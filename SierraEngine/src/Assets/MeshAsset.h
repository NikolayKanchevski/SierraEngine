//
// Created by Nikolay Kanchevski on 6.12.26.
//

#pragma once

#include "Asset.h"

#include "Meshes/MeshImporter.h"
#include "../Rendering/Objects/ArenaAllocator.h"

namespace SierraEngine
{

    struct MeshAssetCreateInfo
    {
        ArenaAllocator& arenaAllocator;

        const MeshSettings& settings = { };
        const MeshProperties& properties;

        std::span<const Vertex> vertices = { };
        std::span<const u32> indices = { };
    };

    class MeshAsset final : public Asset
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit MeshAsset(const MeshAssetCreateInfo& createInfo);
 
        /* --- GETTER METHODS --- */
        [[nodiscard]] const MeshView& GetMesh() const { return mesh; }
        [[nodiscard]] const MeshBounds& GetBounds() const { return bounds; }

        [[nodiscard]] AssetType GetType() const override { return AssetType::Mesh; }

    private:
        MeshView mesh = { };
        MeshBounds bounds = { };

    };

}
