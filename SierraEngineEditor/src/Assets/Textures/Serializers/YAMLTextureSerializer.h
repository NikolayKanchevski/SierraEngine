//
// Created by Nikolay Kanchevski on 16.07.24.
//

#pragma once

#include <SierraEngine/src/Assets/Textures/TextureSerializer.h>

#include "../../Serializers/YAMLSerializer.h"

namespace SierraEngine
{

    class YAMLTextureSerializer final : public TextureSerializer, public YAMLSerializer
    {
    public:
        /* --- CONSTRUCTORS --- */
        YAMLTextureSerializer() noexcept = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<SerializedTexture> Serialize(const TextureSerializeInfo& serializeInfo, TextureID& outID) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetSignature GetSignature() const noexcept override { return { .format = { 'Y', 'A' }, .type = { 'T', 'X' } }; }
        [[nodiscard]] AssetVersion GetVersion() const noexcept override { return AssetVersion({ 1, 0, 0 }); }

        /* --- COPY SEMANTICS --- */
        YAMLTextureSerializer(const YAMLTextureSerializer&) = delete;
        YAMLTextureSerializer& operator=(const YAMLTextureSerializer&) = delete;

        /* --- MOVE SEMANTICS --- */
        YAMLTextureSerializer(YAMLTextureSerializer&&) noexcept = default;
        YAMLTextureSerializer& operator=(YAMLTextureSerializer&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~YAMLTextureSerializer() noexcept override = default;

    };

}