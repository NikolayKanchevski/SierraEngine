//
// Created by Nikolay Kanchevski on 6.12.26.
//

#pragma once

#include "Asset.h"

#include "../Rendering/Objects/ArenaAllocator.h"

namespace SierraEngine
{

    struct MeshAssetCreateInfo
    {
        ArenaAllocator& arenaAllocator;

        std::span<const Vertex> vertices = { };
        std::span<const u32> indices = { };
    };

    class MeshAsset final : public Asset
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit MeshAsset(const MeshAssetCreateInfo& createInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] const MeshView& GetView() const { return view; }
        [[nodiscard]] AssetType GetType() const override { return AssetType::Mesh; }

    private:
        MeshView view = { };

    };

}
