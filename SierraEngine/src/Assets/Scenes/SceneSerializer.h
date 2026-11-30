//
// Created by Nikolay Kanchevski on 30.11.26.
//

#pragma once

#include "../AssetSerializer.h"
#include "../AssetMetadata.h"
#include "../../Scene/Scene.h"

namespace SierraEngine
{

    struct SceneSerializeInfo
    {
        AssetMetadata metadata = { };
        const Scene& scene;
    };

    using SerializedScene = SerializedAsset;

    class SIERRA_ENGINE_API SceneSerializer : public virtual AssetSerializer
    {
    public:
        /* --- CONSTANTS --- */
        constexpr static AssetTypeSignature TYPE_SIGNATURE = { 'S', 'C' };

        /* --- POLLING METHODS --- */
        [[nodiscard]] virtual std::optional<SerializedScene> Serialize(const SceneSerializeInfo& serializeInfo, SceneID& outID) const = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetTypeSignature GetTypeSignature() const noexcept override { return TYPE_SIGNATURE; }

        /* --- COPY SEMANTICS --- */
        SceneSerializer(const SceneSerializer&) = delete;
        SceneSerializer& operator=(const SceneSerializer&) = delete;

        /* --- DESTRUCTOR --- */
        ~SceneSerializer() noexcept override = default;

    protected:
        /* --- CONSTRUCTORS --- */
        SceneSerializer() noexcept = default;

        /* --- MOVE SEMANTICS --- */
        SceneSerializer(SceneSerializer&&) noexcept = default;
        SceneSerializer& operator=(SceneSerializer&&) noexcept = default;

    };

}
