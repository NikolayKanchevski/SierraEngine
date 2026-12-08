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
        explicit YAMLMaterialImporter(const SerializedAssetData& data) noexcept;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<MaterialID> ImportID() const override;
        [[nodiscard]] std::optional<AssetMetadata> ImportMetadata() const override;
        [[nodiscard]] std::optional<ImportedMaterial> Import(Sierra::Stream& blob) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetSignature GetSignature() const noexcept override { return { .format = { 'Y', 'A' }, .type = { 'M', 'T' } }; }
        [[nodiscard]] AssetVersion GetVersion() const noexcept override { return AssetVersion({ 1, 0, 0 }); }

        /* --- COPY SEMANTICS --- */
        YAMLMaterialImporter(const YAMLMaterialImporter&) = delete;
        YAMLMaterialImporter& operator=(const YAMLMaterialImporter&) = delete;

        /* --- MOVE SEMANTICS --- */
        YAMLMaterialImporter(YAMLMaterialImporter&&) noexcept = default;
        YAMLMaterialImporter& operator=(YAMLMaterialImporter&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~YAMLMaterialImporter() noexcept override = default;

    private:
        ryml::Tree tree;
        ryml::ConstNodeRef rootNode;

    };

}