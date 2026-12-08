//
// Created by Nikolay Kanchevski on 22.11.24.
//

#pragma once

#include <SierraEngine/src/Assets/Materials/MaterialImporter.h>

#include "../../Importers/YAMLImporter.h"

namespace SierraEngine
{

    class YAMLMaterialImporter final : public MaterialImporter, public YAMLImporter
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit YAMLMaterialImporter(const SerializedAssetData& data);

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<MaterialID> ImportID() const override;
        [[nodiscard]] std::optional<AssetMetadata> ImportMetadata() const override;
        [[nodiscard]] std::optional<ImportedMaterial> Import(Sierra::Stream& blob) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetSignature GetSignature() const override { return { .format = { 'Y', 'A' }, .type = { 'M', 'T' } }; }
        [[nodiscard]] AssetVersion GetVersion() const override { return AssetVersion({ 1, 0, 0 }); }

    private:
        ryml::Tree tree;
        ryml::ConstNodeRef rootNode;

    };

}