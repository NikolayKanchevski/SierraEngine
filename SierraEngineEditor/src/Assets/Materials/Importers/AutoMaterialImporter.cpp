//
// Created by Nikolay Kanchevski on 28.12.24.
//

#include "AutoMaterialImporter.h"

#include "YAMLMaterialImporter.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    AutoMaterialImporter::AutoMaterialImporter(const SerializedAssetData& data, Sierra::Stream& givenBlob) noexcept
        : blob(&givenBlob)
    {
        if (givenBlob.GetSize() < sizeof(AssetSignature))
        {
            APP_WARNING("Cannot automatically import serialized material, as its blob is too small to contain an asset signature");
            return;
        }

        AssetHeader header = { };
        givenBlob.PeekAs(header);

        if (header.signature.type != MaterialImporter::TYPE_SIGNATURE)
        {
            APP_WARNING("Cannot automatically import material, as provided asset is not in fact one");
            return;
        }

        if (header.signature.format == YAMLMaterialImporter::FORMAT_SIGNATURE)
        {
            strategy = std::make_unique<YAMLMaterialImporter>(data);
            return;
        }

        APP_WARNING("Cannot import serialized material, as its serialized format could not be deduced");
    }

    /* --- POLLING METHODS --- */

    std::optional<MaterialID> AutoMaterialImporter::ImportID() const noexcept
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->ImportID();
    }

    std::optional<AssetMetadata> AutoMaterialImporter::ImportMetadata() const noexcept
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->ImportMetadata();
    }

    std::optional<ImportedMaterial> AutoMaterialImporter::Import() const noexcept
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->Import(*blob);
    }

}
