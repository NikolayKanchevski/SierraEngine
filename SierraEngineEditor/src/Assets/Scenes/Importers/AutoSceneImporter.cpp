//
// Created by Nikolay Kanchevski on 30.11.26.
//

#include "AutoSceneImporter.h"

#include "YAMLSceneImporter.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    AutoSceneImporter::AutoSceneImporter(const SerializedAssetData& data, Sierra::Stream& givenBlob) noexcept
        : blob(&givenBlob)
    {
        if (givenBlob.GetSize() < sizeof(AssetSignature))
        {
            APP_WARNING("Cannot automatically import serialized scene, as its blob is too small to contain an asset signature");
            return;
        }

        AssetHeader header = { };
        givenBlob.PeekAs(header);

        if (header.signature.type != SceneImporter::TYPE_SIGNATURE)
        {
            APP_WARNING("Cannot automatically import scene, as provided asset is not in fact one");
            return;
        }

        if (header.signature.format == YAMLSceneImporter::FORMAT_SIGNATURE)
        {
            strategy = std::make_unique<YAMLSceneImporter>(data);
            return;
        }

        APP_WARNING("Cannot import serialized scene, as its serialized format could not be deduced");
    }

    /* --- POLLING METHODS --- */

    std::optional<SceneID> AutoSceneImporter::ImportID() const noexcept
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->ImportID();
    }

    std::optional<AssetMetadata> AutoSceneImporter::ImportMetadata() const noexcept
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->ImportMetadata();
    }

    std::optional<ImportedScene> AutoSceneImporter::Import() const noexcept
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->Import(*blob);
    }

}
