//
// Created by Nikolay Kanchevski on 28.12.24.
//

#include "AutoTextureImporter.h"

#include "YAMLTextureImporter.h"

#define TRY_IMPORTER(TYPE) if (signature.format == TYPE::FORMAT_SIGNATURE) return TYPE().Import(importInfo);

namespace SierraEngine
{

    /* --- POLLING METHODS --- */

    std::optional<ImportedTexture> AutoTextureImporter::Import(const TextureImportInfo& importInfo) noexcept
    {
        if (importInfo.serializedTexture.blob.size() < sizeof(AssetSignature))
        {
            APP_WARNING("Could not automatically import serialized texture, as its blob is too small to contain an asset signature");
            return std::nullopt;
        }

        const AssetSignature& signature = reinterpret_cast<const AssetSignature&>(*importInfo.serializedTexture.blob.data());
        if (signature.type != TextureImporter::TYPE_SIGNATURE) return std::nullopt;

        TRY_IMPORTER(YAMLTextureImporter);

        APP_WARNING("Failed to not automatically import serialized texture, as its importer type could not be deduced");
        return std::nullopt;
    }

}