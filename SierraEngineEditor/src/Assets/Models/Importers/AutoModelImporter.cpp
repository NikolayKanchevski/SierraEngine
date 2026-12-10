//
// Created by Nikolay Kanchevski on 24.11.26.
//

#include "AutoModelImporter.h"

#include "YAMLModelImporter.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    AutoModelImporter::AutoModelImporter(const SerializedAssetData& data, Sierra::Stream& givenBlob)
        : blob(&givenBlob)
    {
        AssetHeader header = { };
        if (givenBlob.PeekAs(header) != Sierra::StreamResult::Success)
        {
            APP_WARNING("Cannot automatically import serialized model, as its asset header could not be read");
            return;
        }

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

    std::optional<ModelID> AutoModelImporter::ImportID() const
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->ImportID();
    }

    std::optional<AssetMetadata> AutoModelImporter::ImportMetadata() const
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->ImportMetadata();
    }

    std::optional<ImportedModel> AutoModelImporter::Import() const
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->Import(*blob);
    }

}
