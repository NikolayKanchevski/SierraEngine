//
// Created by Nikolay Kanchevski on 18.11.26.
//

#include "AutoShaderImporter.h"

#include "YAMLShaderImporter.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    AutoShaderImporter::AutoShaderImporter(const SerializedAssetData& data, Sierra::Stream& givenBlob) noexcept
        : blob(&givenBlob)
    {
        if (givenBlob.GetSize() < sizeof(AssetSignature))
        {
            APP_WARNING("Cannot automatically import serialized shader, as its blob is too small to contain an asset signature");
            return;
        }

        AssetHeader header = { };
        givenBlob.PeekAs(header);

        if (header.signature.type != ShaderImporter::TYPE_SIGNATURE)
        {
            APP_WARNING("Cannot automatically import shader, as provided asset is not in fact one");
            return;
        }

        if (header.signature.format == YAMLShaderImporter::FORMAT_SIGNATURE)
        {
            strategy = std::make_unique<YAMLShaderImporter>(data);
            return;
        }

        APP_WARNING("Cannot import serialized shader, as its serialized format could not be deduced");
    }

    /* --- POLLING METHODS --- */

    std::optional<ShaderID> AutoShaderImporter::ImportID() const noexcept
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->ImportID();
    }

    std::optional<AssetMetadata> AutoShaderImporter::ImportMetadata() const noexcept
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->ImportMetadata();
    }

    std::optional<ImportedShader> AutoShaderImporter::Import(const ShaderImportInfo& importInfo) const noexcept
    {
        if (strategy == nullptr)
            return std::nullopt;

        return strategy->Import(*blob, importInfo);
    }

}
