//
// Created by Nikolay Kanchevski on 28.12.24.
//

#include "AutoTextureImporter.h"

#include "YAMLTextureImporter.h"

#define TRY_IMPORTER(TYPE) if (signature.format == TYPE::FORMAT_SIGNATURE) importer = std::make_unique<TYPE>(data);

namespace SierraEngine
{

    /* --- POLLING METHODS --- */

    AutoTextureImporter::AutoTextureImporter(const SerializedAssetData& data, Sierra::Stream& givenBlob) noexcept
        : blob(&givenBlob)
    {
        if (givenBlob.GetSize() < sizeof(AssetSignature))
        {
            APP_WARNING("Cannot automatically import serialized texture, as its blob is too small to contain an asset signature");
            return;
        }

        AssetHeader header = { };
        givenBlob.PeekAs(header);

        if (header.signature.type != TextureImporter::TYPE_SIGNATURE)
        {
            APP_WARNING("Cannot automatically import texture, as provided asset is not in fact one");
            return;
        }

        if (header.signature.format == YAMLTextureImporter::FORMAT_SIGNATURE)
        {
            strategy = std::make_unique<YAMLTextureImporter>(data);
            return;
        }

        APP_WARNING("Cannot import serialized texture, as its serialized format could not be deduced");
    }

    std::optional<TextureID> AutoTextureImporter::ImportID() const noexcept
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->ImportID();
    }

    std::optional<AssetMetadata> AutoTextureImporter::ImportMetadata() const noexcept
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->ImportMetadata();
    }

    std::optional<TextureProperties> AutoTextureImporter::ImportProperties() const noexcept
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->ImportProperties();
    }

    std::optional<ImportedTexture> AutoTextureImporter::Import(const TextureImportInfo& importInfo) const noexcept
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->Import(*blob, importInfo);
    }

}