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
        YAMLMaterialSerializer() noexcept = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<SerializedMaterial> Serialize(const MaterialSerializeInfo& serializeInfo, MaterialID& outID) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetSignature GetSignature() const noexcept override { return { .format = { 'Y', 'A' }, .type = { 'M', 'T' } }; }
        [[nodiscard]] AssetVersion GetVersion() const noexcept override { return AssetVersion({ 1, 0, 0 }); }

        /* --- COPY SEMANTICS --- */
        YAMLMaterialSerializer(const YAMLMaterialSerializer&) = delete;
        YAMLMaterialSerializer& operator=(const YAMLMaterialSerializer&) = delete;

        /* --- MOVE SEMANTICS --- */
        YAMLMaterialSerializer(YAMLMaterialSerializer&&) noexcept = default;
        YAMLMaterialSerializer& operator=(YAMLMaterialSerializer&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~YAMLMaterialSerializer() noexcept override = default;
    };

}