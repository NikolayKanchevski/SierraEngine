//
// Created by Nikolay Kanchevski on 30.11.26.
//

#pragma once

#include <SierraEngine/src/Assets/Scenes/SceneImporter.h>

#include "../../Importers/YAMLImporter.h"

namespace SierraEngine
{

    class YAMLSceneImporter final : public SceneImporter, public YAMLImporter
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit YAMLSceneImporter(const SerializedAssetData& data);

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<SceneID> ImportID() const override;
        [[nodiscard]] std::optional<AssetMetadata> ImportMetadata() const override;
        [[nodiscard]] std::optional<ImportedScene> Import(Sierra::Stream& blob, const SceneImportInfo& importInfo) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetSignature GetSignature() const override { return { .format = { 'Y', 'A' }, .type = { 'S', 'C' } }; }
        [[nodiscard]] AssetVersion GetVersion() const override { return AssetVersion({ 1, 0, 0 }); }

    private:
        ryml::Tree tree;
        ryml::ConstNodeRef rootNode;

    };

}
