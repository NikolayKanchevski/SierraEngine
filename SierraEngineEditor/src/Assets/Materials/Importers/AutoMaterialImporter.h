//
// Created by Nikolay Kanchevski on 28.12.24.
//

#pragma once

#include <SierraEngine/src/Assets/Materials/MaterialImporter.h>

namespace SierraEngine
{

    class AutoMaterialImporter final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit AutoMaterialImporter(const SerializedAssetData& data, Sierra::Stream& blob);

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<MaterialID> ImportID() const;
        [[nodiscard]] std::optional<AssetMetadata> ImportMetadata() const;
        [[nodiscard]] std::optional<ImportedMaterial> Import() const;

    private:
        Sierra::Stream* blob;
        std::unique_ptr<MaterialImporter> strategy = nullptr;

    };

}
