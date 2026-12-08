//
// Created by Nikolay Kanchevski on 6.12.26.
//

#pragma once

#include <SierraEngine/src/Assets/Meshes/MeshImporter.h>

#include "../../Importers/YAMLImporter.h"

namespace SierraEngine
{

    class YAMLMeshImporter final : public MeshImporter, public YAMLImporter
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit YAMLMeshImporter(const SerializedAssetData& data) noexcept;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<MeshID> ImportID() const override;
        [[nodiscard]] std::optional<AssetMetadata> ImportMetadata() const override;
        [[nodiscard]] std::optional<ImportedMesh> Import(Sierra::Stream& blob) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetSignature GetSignature() const noexcept override { return { .format = { 'Y', 'A' }, .type = { 'M', 'S' } }; }
        [[nodiscard]] AssetVersion GetVersion() const noexcept override { return AssetVersion({ 1, 0, 0 }); }

        /* --- COPY SEMANTICS --- */
        YAMLMeshImporter(const YAMLMeshImporter&) = delete;
        YAMLMeshImporter& operator=(const YAMLMeshImporter&) = delete;

        /* --- MOVE SEMANTICS --- */
        YAMLMeshImporter(YAMLMeshImporter&&) noexcept = default;
        YAMLMeshImporter& operator=(YAMLMeshImporter&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~YAMLMeshImporter() noexcept override = default;

    private:
        ryml::Tree tree;
        ryml::ConstNodeRef rootNode;

    };

}