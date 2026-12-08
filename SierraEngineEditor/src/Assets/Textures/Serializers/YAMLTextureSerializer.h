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
        YAMLTextureSerializer() = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<SerializedTexture> Serialize(const TextureSerializeInfo& serializeInfo, TextureID& outID) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetSignature GetSignature() const override { return { .format = { 'Y', 'A' }, .type = { 'T', 'X' } }; }
        [[nodiscard]] AssetVersion GetVersion() const override { return AssetVersion({ 1, 0, 0 }); }

    };

}