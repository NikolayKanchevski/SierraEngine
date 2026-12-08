//
// Created by Nikolay Kanchevski on 18.11.26.
//

#pragma once

#include <SierraEngine/src/Assets/Shaders/ShaderSerializer.h>

#include "../../Serializers/YAMLSerializer.h"

namespace SierraEngine
{

    class YAMLShaderSerializer final : public ShaderSerializer, public YAMLSerializer
    {
    public:
        /* --- CONSTRUCTORS --- */
        YAMLShaderSerializer() = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<SerializedShader> Serialize(const ShaderSerializeInfo& serializeInfo, ShaderID& outID) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetSignature GetSignature() const override { return { .format = { 'Y', 'A' }, .type = { 'S', 'H' } }; }
        [[nodiscard]] AssetVersion GetVersion() const override { return AssetVersion({ 1, 0, 0 }); }

    };

}
