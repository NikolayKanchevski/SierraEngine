//
// Created by Nikolay Kanchevski on 30.10.24.
//

#pragma once

#include <SierraEngine/src/Assets/Textures/TextureImporter.h>

#include "../../Importers/YAMLImporter.h"

namespace SierraEngine
{

    class YAMLTextureImporter final : public TextureImporter, public YAMLImporter
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit YAMLTextureImporter(const SerializedAssetData& data) noexcept;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<TextureID> ImportID() const override;
        [[nodiscard]] std::optional<AssetMetadata> ImportMetadata() const override;
        [[nodiscard]] std::optional<TextureProperties> ImportProperties() const override;
        [[nodiscard]] std::optional<ImportedTexture> Import(Sierra::Stream& blob, const TextureImportInfo& importInfo) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetVersion GetVersion() const noexcept override { return AssetVersion({ 1, 0, 0 }); }

        /* --- COPY SEMANTICS --- */
        YAMLTextureImporter(const YAMLTextureImporter&) = delete;
        YAMLTextureImporter& operator=(const YAMLTextureImporter&) = delete;

        /* --- MOVE SEMANTICS --- */
        YAMLTextureImporter(YAMLTextureImporter&&) noexcept = default;
        YAMLTextureImporter& operator=(YAMLTextureImporter&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~YAMLTextureImporter() noexcept override = default;

    private:
        ryml::Tree tree;
        ryml::ConstNodeRef rootNode;

    };

}