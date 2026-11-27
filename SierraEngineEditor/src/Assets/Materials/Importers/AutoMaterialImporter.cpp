//
// Created by Nikolay Kanchevski on 28.12.24.
//

#include "AutoMaterialImporter.h"

#include "YAMLMaterialImporter.h"

#define TRY_IMPORTER(TYPE) if (signature.format == TYPE::FORMAT_SIGNATURE) return TYPE().Import(importInfo);

namespace SierraEngine
{

    /* --- POLLING METHODS --- */

    std::optional<ImportedMaterial> AutoMaterialImporter::Import(const MaterialImportInfo& importInfo) noexcept
    {
        if (importInfo.serializedMaterial.blob.size() < sizeof(AssetSignature))
        {
            APP_WARNING("Could not automatically import serialized material, as its blob is too small to contain an asset signature");
            return std::nullopt;
        }

        const AssetSignature& signature = reinterpret_cast<const AssetSignature&>(*importInfo.serializedMaterial.blob.data());
        if (signature.type != MaterialImporter::TYPE_SIGNATURE) return std::nullopt;

        TRY_IMPORTER(YAMLMaterialImporter);

        APP_WARNING("Failed to not automatically import serialized material, as its importer type could not be deduced");
        return std::nullopt;
    }

}