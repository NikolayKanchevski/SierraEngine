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
        std::span<const uint32> indices = { };
    };

    class MeshAsset final : public Asset
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit MeshAsset(const MeshAssetCreateInfo& createInfo) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] const MeshView& GetView() const noexcept { return view; }
        [[nodiscard]] AssetType GetType() const noexcept override { return AssetType::Mesh; }

        /* --- COPY SEMANTICS --- */
        MeshAsset(const MeshAsset&) = delete;
        MeshAsset& operator=(const MeshAsset&) = delete;

        /* --- MOVE SEMANTICS --- */
        MeshAsset(MeshAsset&&) noexcept = default;
        MeshAsset& operator=(MeshAsset&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~MeshAsset() noexcept override = default;

    private:
        MeshView view = { };

    };

}
