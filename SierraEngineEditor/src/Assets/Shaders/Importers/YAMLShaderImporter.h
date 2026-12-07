//
// Created by Nikolay Kanchevski on 18.11.26.
//

#pragma once

#include <SierraEngine/src/Assets/Shaders/ShaderImporter.h>

#include "../../Importers/YAMLImporter.h"

namespace SierraEngine
{

    class YAMLShaderImporter final : public ShaderImporter, public YAMLImporter
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit YAMLShaderImporter(const SerializedAssetData& data) noexcept;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<ShaderID> ImportID() const override;
        [[nodiscard]] std::optional<AssetMetadata> ImportMetadata() const override;
        [[nodiscard]] std::optional<ImportedShader> Import(Sierra::Stream& blob, const ShaderImportInfo& importInfo) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetVersion GetVersion() const noexcept override { return AssetVersion({ 1, 0, 0 }); }

        /* --- COPY SEMANTICS --- */
        YAMLShaderImporter(const YAMLShaderImporter&) = delete;
        YAMLShaderImporter& operator=(const YAMLShaderImporter&) = delete;

        /* --- MOVE SEMANTICS --- */
        YAMLShaderImporter(YAMLShaderImporter&&) noexcept = default;
        YAMLShaderImporter& operator=(YAMLShaderImporter&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~YAMLShaderImporter() noexcept override = default;

    private:
        ryml::Tree tree;
        ryml::ConstNodeRef rootNode;

    };

}
