//
// Created by Nikolay Kanchevski on 6.11.24.
//

#pragma once

#include "../AssetImporter.h"

#include "TextureSerializer.h"

namespace SierraEngine
{

    struct TextureImportInfo
    {
        Sierra::ImageFormat format = Sierra::ImageFormat::Undefined;
    };

    struct TextureProperties
    {
        TextureType type = TextureType::Unknown;
        Sierra::Dimensions2D dimensions = { };

        uint32 levelCount = 0;
        uint32 layerCount = 0;

        Sierra::ImageFormat format = Sierra::ImageFormat::Undefined;
        TextureCompression compression = TextureCompression::None;
    };

    struct ImportedTexture
    {
        TextureID ID = { };
        AssetHeader header = { };
        AssetMetadata metadata = { };
        TextureSettings settings = { };

        TextureProperties properties = { };
        std::vector<uint8> buffer = { };
    };

    class SIERRA_ENGINE_API TextureImporter : public virtual AssetImporter
    {
    public:
        /* --- CONSTANTS METHODS --- */
        constexpr static AssetTypeSignature TYPE_SIGNATURE = { 'T', 'X' };

        /* --- POLLING METHODS --- */
        [[nodiscard]] virtual std::optional<TextureID> ImportID() const = 0;
        [[nodiscard]] virtual std::optional<AssetMetadata> ImportMetadata() const = 0;
        [[nodiscard]] virtual std::optional<TextureProperties> ImportProperties() const = 0;
        [[nodiscard]] virtual std::optional<ImportedTexture> Import(Sierra::Stream& blob, const TextureImportInfo& importInfo) const = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetTypeSignature GetTypeSignature() const noexcept override { return TYPE_SIGNATURE; }

        /* --- COPY SEMANTICS --- */
        TextureImporter(const TextureImporter&) = delete;
        TextureImporter& operator=(const TextureImporter&) = delete;

        /* --- DESTRUCTOR --- */
        ~TextureImporter() noexcept override = default;

    protected:
        /* --- CONSTRUCTORS --- */
        TextureImporter() noexcept = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] Sierra::StreamResult ImportBlob(Sierra::Stream& blob, Sierra::ImageFormat format, const TextureProperties& properties, std::vector<uint8>& outBuffer) const;

        /* --- MOVE SEMANTICS --- */
        TextureImporter(TextureImporter&&) noexcept = default;
        TextureImporter& operator=(TextureImporter&&) noexcept = default;

    };

}