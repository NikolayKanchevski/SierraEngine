//
// Created by Nikolay Kanchevski on 11.24.26.
//

#include "AutoModelImporter.h"

#include "YAMLModelImporter.h"

#define TRY_IMPORTER(TYPE) if (signature.format == TYPE::FORMAT_SIGNATURE) return TYPE().Import(importInfo);

namespace SierraEngine
{

    [[nodiscard]] std::optional<ImportedModel> AutoModelImporter::Import(const ModelImportInfo& importInfo)
    {
        if (importInfo.serializedModel.blob.size() < sizeof(AssetSignature))
        {
            APP_WARNING("Could not automatically import serialized model, as its blob is too small to contain an asset signature");
            return std::nullopt;
        }

        const AssetSignature& signature = reinterpret_cast<const AssetSignature&>(*importInfo.serializedModel.blob.data());
        if (signature.type != ModelImporter::TYPE_SIGNATURE) return std::nullopt;

        TRY_IMPORTER(YAMLModelImporter);

        APP_WARNING("Failed to not automatically import serialized model, as its importer type could not be deduced");
        return std::nullopt;

    }

}