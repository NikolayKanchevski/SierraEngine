//
// Created by Nikolay Kanchevski on 30.11.26.
//

#pragma once

#include <SierraEngine/src/Assets/Scenes/SceneImporter.h>

namespace SierraEngine
{

    class AutoSceneImporter final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit AutoSceneImporter(const SerializedAssetData& data, Sierra::Stream& blob);

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<SceneID> ImportID() const;
        [[nodiscard]] std::optional<AssetMetadata> ImportMetadata() const;
        [[nodiscard]] std::optional<ImportedScene> Import(const SceneImportInfo& importInfo) const;

    private:
        Sierra::Stream* blob;
        std::unique_ptr<SceneImporter> strategy = nullptr;

    };

}
