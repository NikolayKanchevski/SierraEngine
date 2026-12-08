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
        YAMLSceneSerializer() noexcept = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<SerializedScene> Serialize(const SceneSerializeInfo& serializeInfo, SceneID& outID) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetSignature GetSignature() const noexcept override { return { .format = { 'Y', 'A' }, .type = { 'S', 'C' } }; }
        [[nodiscard]] AssetVersion GetVersion() const noexcept override { return AssetVersion({ 1, 0, 0 }); }

        /* --- COPY SEMANTICS --- */
        YAMLSceneSerializer(const YAMLSceneSerializer&) = delete;
        YAMLSceneSerializer& operator=(const YAMLSceneSerializer&) = delete;

        /* --- MOVE SEMANTICS --- */
        YAMLSceneSerializer(YAMLSceneSerializer&&) noexcept = default;
        YAMLSceneSerializer& operator=(YAMLSceneSerializer&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~YAMLSceneSerializer() noexcept override = default;

    };

}
