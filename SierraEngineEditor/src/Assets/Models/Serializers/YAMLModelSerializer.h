//
// Created by Nikolay Kanchevski on 30.12.24.
//

#pragma once

#include <SierraEngine/src/Assets/Models/ModelSerializer.h>

#include "../../Serializers/YAMLSerializer.h"

namespace SierraEngine
{

    class YAMLModelSerializer final : public ModelSerializer, public YAMLSerializer
    {
    public:
        /* --- CONSTRUCTORS --- */
        YAMLModelSerializer() = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<SerializedModel> Serialize(const ModelSerializeInfo& serializeInfo, SerializedModelDependencies& outDependencies, ModelID& outID) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetSignature GetSignature() const override { return { .format = { 'Y', 'A' }, .type = { 'M', 'D' } }; }
        [[nodiscard]] AssetVersion GetVersion() const override { return AssetVersion({ 2, 0, 0 }); }

    };

}