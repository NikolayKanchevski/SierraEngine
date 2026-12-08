//
// Created by Nikolay Kanchevski on 30.11.26.
//

#pragma once

#include <SierraEngine/src/Assets/Scenes/SceneSerializer.h>

#include "../../Serializers/YAMLSerializer.h"

namespace SierraEngine
{

    class YAMLSceneSerializer final : public SceneSerializer, public YAMLSerializer
    {
    public:
        /* --- CONSTRUCTORS --- */
        YAMLSceneSerializer() = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<SerializedScene> Serialize(const SceneSerializeInfo& serializeInfo, SceneID& outID) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetSignature GetSignature() const override { return { .format = { 'Y', 'A' }, .type = { 'S', 'C' } }; }
        [[nodiscard]] AssetVersion GetVersion() const override { return AssetVersion({ 1, 0, 0 }); }

    };

}
