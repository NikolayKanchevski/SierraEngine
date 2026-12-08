//
// Created by Nikolay Kanchevski on 24.11.26.
//

#include "AutoModelImporter.h"

#include "YAMLModelImporter.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    AutoModelImporter::AutoModelImporter(const SerializedAssetData& data, Sierra::Stream& givenBlob) noexcept
        : blob(&givenBlob)
    {
        if (givenBlob.GetSize() < sizeof(AssetSignature))
        {
            APP_WARNING("Cannot automatically import serialized model, as its blob is too small to contain an asset signature");
            return;
        }

        AssetHeader header = { };
        givenBlob.PeekAs(header);

        if (header.signature.type != ModelImporter::TYPE_SIGNATURE)
        {
            APP_WARNING("Cannot automatically import model, as provided asset is not in fact one");
            return;
        }

        if (header.signature.format == YAMLModelImporter::FORMAT_SIGNATURE)
        {
            strategy = std::make_unique<YAMLModelImporter>(data);
            return;
        }

        APP_WARNING("Cannot import serialized model, as its serialized format could not be deduced");
    }

    /* --- POLLING METHODS --- */

    std::optional<ModelID> AutoModelImporter::ImportID() const noexcept
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->ImportID();
    }

    std::optional<AssetMetadata> AutoModelImporter::ImportMetadata() const noexcept
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->ImportMetadata();
    }

    std::optional<ImportedModel> AutoModelImporter::Import() const noexcept
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->Import(*blob);
    }

}
