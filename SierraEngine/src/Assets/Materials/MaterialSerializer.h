//
// Created by Nikolay Kanchevski on 19.11.24.
//

#pragma once

#include "../AssetSerializer.h"

#include "../AssetID.h"
#include "../AssetMetadata.h"

namespace SierraEngine
{

    enum class AlphaMode : bool
    {
        Opaque,
        Transparent
    };

    enum class CullMode : bool
    {
        SingleSided,
        DoubleSided
    };

    struct MaterialAlbedo
    {
        ColorRGB<float32> tint = { 1.0f, 1.0f, 1.0f };
        std::optional<TextureID> texture = std::nullopt;
    };

    struct MaterialSpecular
    {
        float32 shininess = 32.0f;
        std::optional<TextureID> texture = std::nullopt;
    };

    struct MaterialNormal
    {
        std::optional<TextureID> texture = std::nullopt;
    };

    struct MaterialSettings
    {
        MaterialAlbedo albedo = { };
        MaterialSpecular specular = { };
        MaterialNormal normal = { };

        AlphaMode alphaMode = AlphaMode::Opaque;
        CullMode cullMode = CullMode::SingleSided;
    };

    struct MaterialSerializeInfo
    {
        AssetMetadata metadata = { };
        MaterialSettings settings = { };
    };

    using SerializedMaterial = SerializedAsset;

    class SIERRA_ENGINE_API MaterialSerializer : public virtual AssetSerializer
    {
    public:
        /* --- CONSTANTS METHODS --- */
        constexpr static AssetTypeSignature TYPE_SIGNATURE = { 'M', 'T' };

        /* --- POLLING METHODS --- */
        [[nodiscard]] virtual std::optional<SerializedMaterial> Serialize(const MaterialSerializeInfo& serializeInfo, MaterialID& outID) const = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetTypeSignature GetTypeSignature() const noexcept override { return TYPE_SIGNATURE; }

        /* --- COPY SEMANTICS --- */
        MaterialSerializer(const MaterialSerializer&) = delete;
        MaterialSerializer& operator=(const MaterialSerializer&) = delete;

        /* --- DESTRUCTOR --- */
        ~MaterialSerializer() noexcept override = default;

    protected:
        /* --- CONSTRUCTORS --- */
        MaterialSerializer() noexcept = default;

        /* --- MOVE SEMANTICS --- */
        MaterialSerializer(MaterialSerializer&&) noexcept = default;
        MaterialSerializer& operator=(MaterialSerializer&&) noexcept = default;

    };

}
