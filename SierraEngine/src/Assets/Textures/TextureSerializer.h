//
// Created by Nikolay Kanchevski on 16.07.24.
//

#pragma once

#include "../AssetSerializer.h"
#include "../AssetMetadata.h"

#include "ImageLoader.h"
#include "ImageCompressor.h"

namespace SierraEngine
{

    enum class TextureFilter
    {
        Pixelated,
        Smooth
    };

    enum class TextureType : u8
    {
        Unknown,
        Albedo,
        Specular,
        Normal,
        Skybox
    };

    struct TextureSettings
    {
        TextureFilter filter = TextureFilter::Smooth;
    };

    enum class TextureCompression : u8
    {
        None,
        BasisUniversal
    };

    struct TextureCompressionSettings
    {
        TextureCompression compression = TextureCompression::None;
        TextureCompressionAggressiveness aggressiveness = TextureCompressionAggressiveness::Standard;
        TextureCompressionQuality quality = TextureCompressionQuality::Standard;
    };

    struct TextureSerializeInfo
    {
        AssetMetadata metadata = { };
        TextureSettings settings = { };

        TextureType type = TextureType::Unknown;
        TextureCompressionSettings compressionSettings = { };
        std::span<const LoadedImageLevel> levels = { };
    };

    using SerializedTexture = SerializedAsset;

    class SIERRA_ENGINE_API TextureSerializer : public virtual AssetSerializer
    {
    public:
        /* --- CONSTANTS --- */
        constexpr static AssetTypeSignature TYPE_SIGNATURE = { 'T', 'X' };

        /* --- POLLING METHODS --- */
        [[nodiscard]] virtual std::optional<SerializedTexture> Serialize(const TextureSerializeInfo& serializeInfo, TextureID& outID) const = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetTypeSignature GetTypeSignature() const override { return TYPE_SIGNATURE; }

    protected:
        /* --- CONSTRUCTORS --- */
        TextureSerializer() = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] Sierra::StreamResult SerializeBlob(Sierra::Stream& blob, const TextureSerializeInfo& serializeInfo) const;

        /* --- GETTER METHODS --- */
        [[nodiscard]] size GetTextureMemorySize(const TextureSerializeInfo& serializeInfo) const;

    };

}
