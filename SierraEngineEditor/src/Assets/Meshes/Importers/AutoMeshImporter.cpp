//
// Created by Nikolay Kanchevski on 6.12.26.
//

#include "AutoMeshImporter.h"

#include "YAMLMeshImporter.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    AutoMeshImporter::AutoMeshImporter(const SerializedAssetData& data, Sierra::Stream& givenBlob) noexcept
        : blob(&givenBlob)
    {
        if (givenBlob.GetSize() < sizeof(AssetSignature))
        {
            APP_WARNING("Cannot automatically import serialized mesh, as its blob is too small to contain an asset signature");
            return;
        }

        AssetHeader header = { };
        givenBlob.PeekAs(header);

        if (header.signature.type != MeshImporter::TYPE_SIGNATURE)
        {
            APP_WARNING("Cannot automatically import mesh, as provided asset is not in fact one");
            return;
        }

        if (header.signature.format == YAMLMeshImporter::FORMAT_SIGNATURE)
        {
            strategy = std::make_unique<YAMLMeshImporter>(data);
            return;
        }

        APP_WARNING("Cannot import serialized mesh, as its serialized format could not be deduced");
    }

    /* --- POLLING METHODS --- */

    std::optional<MeshID> AutoMeshImporter::ImportID() const noexcept
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->ImportID();
    }

    std::optional<AssetMetadata> AutoMeshImporter::ImportMetadata() const noexcept
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->ImportMetadata();
    }

    std::optional<ImportedMesh> AutoMeshImporter::Import() const noexcept
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->Import(*blob);
    }

}
