//
// Created by Nikolay Kanchevski on 19.11.24.
//

#pragma once

#include <SierraEngine/src/Assets/Materials/MaterialSerializer.h>

#include "../../Serializers/YAMLSerializer.h"

namespace SierraEngine
{

    class YAMLMaterialSerializer final : public MaterialSerializer, public YAMLSerializer
    {
    public:
        /* --- CONSTRUCTORS --- */
        YAMLMaterialSerializer() = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<SerializedMaterial> Serialize(const MaterialSerializeInfo& serializeInfo, MaterialID& outID) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetSignature GetSignature() const override { return { .format = { 'Y', 'A' }, .type = { 'M', 'T' } }; }
        [[nodiscard]] AssetVersion GetVersion() const override { return AssetVersion({ 1, 0, 0 }); }

    };

}