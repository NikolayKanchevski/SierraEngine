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

        u32 levelCount = 0;
        u32 layerCount = 0;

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
        std::vector<u8> buffer = { };
    };

    class SIERRA_ENGINE_API TextureImporter : public virtual AssetImporter
    {
    public:
        /* --- CONSTANTS --- */
        constexpr static AssetTypeSignature TYPE_SIGNATURE = { 'T', 'X' };

        /* --- POLLING METHODS --- */
        [[nodiscard]] virtual std::optional<TextureID> ImportID() const = 0;
        [[nodiscard]] virtual std::optional<AssetMetadata> ImportMetadata() const = 0;
        [[nodiscard]] virtual std::optional<TextureProperties> ImportProperties() const = 0;
        [[nodiscard]] virtual std::optional<ImportedTexture> Import(Sierra::Stream& blob, const TextureImportInfo& importInfo) const = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetTypeSignature GetTypeSignature() const override { return TYPE_SIGNATURE; }

    protected:
        /* --- CONSTRUCTORS --- */
        TextureImporter() = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] Sierra::StreamResult ImportBlob(Sierra::Stream& blob, Sierra::ImageFormat format, const TextureProperties& properties, std::vector<u8>& outBuffer) const;

    };

}