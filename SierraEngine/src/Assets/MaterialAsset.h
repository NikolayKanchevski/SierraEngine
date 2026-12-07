//
// Created by Nikolay Kanchevski on 12.6.26.
//

#pragma once

#include "Asset.h"
#include "Materials/MaterialSerializer.h"

namespace SierraEngine
{

    struct MaterialAssetCreateInfo
    {
        MaterialSettings settings = { };
    };

    class SIERRA_ENGINE_API MaterialAsset final : public Asset
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit MaterialAsset(const MaterialAssetCreateInfo& createInfo) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] MaterialSettings& GetSettings() noexcept { return settings; }
        [[nodiscard]] const MaterialSettings& GetSettings() const noexcept { return settings; }

        [[nodiscard]] AssetType GetType() const noexcept override { return AssetType::Material; }

        /* --- COPY SEMANTICS --- */
        MaterialAsset(const MaterialAsset&) = delete;
        MaterialAsset& operator=(const MaterialAsset&) = delete;

        /* --- MOVE SEMANTICS --- */
        MaterialAsset(MaterialAsset&&) noexcept = default;
        MaterialAsset& operator=(MaterialAsset&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~MaterialAsset() noexcept override = default;

    private:
        MaterialSettings settings = { };

    };

}
