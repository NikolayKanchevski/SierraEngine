//
// Created by Nikolay Kanchevski on 28.12.24.
//

#pragma once

#include <SierraEngine/src/Assets/Textures/TextureImporter.h>

namespace SierraEngine
{

    class AutoTextureImporter final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit AutoTextureImporter(const SerializedAssetData& data, Sierra::Stream& blob) noexcept;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<TextureID> ImportID() const noexcept;
        [[nodiscard]] std::optional<AssetMetadata> ImportMetadata() const noexcept;
        [[nodiscard]] std::optional<TextureProperties> ImportProperties() const noexcept;
        [[nodiscard]] std::optional<ImportedTexture> Import(const TextureImportInfo& importInfo) const noexcept;

        /* --- COPY SEMANTICS --- */
        AutoTextureImporter(const AutoTextureImporter&) = delete;
        AutoTextureImporter& operator=(const AutoTextureImporter&) = delete;

        /* --- MOVE SEMANTICS --- */
        AutoTextureImporter(AutoTextureImporter&&) noexcept = default;
        AutoTextureImporter& operator=(AutoTextureImporter&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~AutoTextureImporter() noexcept = default;

    private:
        Sierra::Stream* blob;
        std::unique_ptr<TextureImporter> strategy = nullptr;

    };

}