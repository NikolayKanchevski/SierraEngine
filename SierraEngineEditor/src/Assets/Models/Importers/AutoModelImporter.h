//
// Created by Nikolay Kanchevski on 24.11.26.
//

#pragma once

#include <SierraEngine/src/Assets/Models/ModelImporter.h>

namespace SierraEngine
{

    class AutoModelImporter final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit AutoModelImporter(const SerializedAssetData& data, Sierra::Stream& blob);

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<ModelID> ImportID() const;
        [[nodiscard]] std::optional<AssetMetadata> ImportMetadata() const;
        [[nodiscard]] std::optional<ImportedModel> Import() const;

    private:
        Sierra::Stream* blob;
        std::unique_ptr<ModelImporter> strategy = nullptr;

    };

}
