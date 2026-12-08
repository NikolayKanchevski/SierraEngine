//
// Created by Nikolay Kanchevski on 12.08.25.
//

#pragma once

#include <SierraEngine/src/Assets/Models/ModelImporter.h>

#include "../../Importers/YAMLImporter.h"

namespace SierraEngine
{

    class YAMLModelImporter final : public ModelImporter, public YAMLImporter
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit YAMLModelImporter(const SerializedAssetData& data);

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<ModelID> ImportID() const override;
        [[nodiscard]] std::optional<AssetMetadata> ImportMetadata() const override;
        [[nodiscard]] std::optional<ImportedModel> Import(Sierra::Stream& blob) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetSignature GetSignature() const override { return { .format = { 'Y', 'A' }, .type = { 'M', 'D' } }; }
        [[nodiscard]] AssetVersion GetVersion() const override { return AssetVersion({ 2, 0, 0 }); }

    private:
        ryml::Tree tree;
        ryml::ConstNodeRef rootNode;

    };

}