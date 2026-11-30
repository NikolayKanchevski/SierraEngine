//
// Created by Nikolay Kanchevski on 30.11.26.
//

#include "AutoSceneImporter.h"

#include "YAMLSceneImporter.h"

#define TRY_IMPORTER(TYPE) if (signature.format == TYPE::FORMAT_SIGNATURE) return TYPE().Import(importInfo);

namespace SierraEngine
{

    /* --- POLLING METHODS --- */

    std::optional<ImportedScene> AutoSceneImporter::Import(const SceneImportInfo& importInfo) noexcept
    {
        if (importInfo.serializedScene.blob.size() < sizeof(AssetSignature))
        {
            APP_WARNING("Could not automatically import serialized scene, as its blob is too small to contain an asset signature");
            return std::nullopt;
        }

        const AssetSignature& signature = reinterpret_cast<const AssetSignature&>(*importInfo.serializedScene.blob.data());
        if (signature.type != SceneImporter::TYPE_SIGNATURE) return std::nullopt;

        TRY_IMPORTER(YAMLSceneImporter);

        APP_WARNING("Could not automatically import serialized scene, as its importer type could not be deduced");
        return std::nullopt;
    }

}
