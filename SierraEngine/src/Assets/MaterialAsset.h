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
        explicit MaterialAsset(const MaterialAssetCreateInfo& createInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] auto& GetSettings(this auto& self) { return self.settings; }

        [[nodiscard]] AssetType GetType() const override { return AssetType::Material; }

    private:
        MaterialSettings settings = { };

    };

}
