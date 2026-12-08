//
// Created by Nikolay Kanchevski on 6.12.26.
//

#pragma once

#include <SierraEngine/src/Assets/Meshes/MeshSerializer.h>

#include "../../Serializers/YAMLSerializer.h"

namespace SierraEngine
{

    class YAMLMeshSerializer final : public MeshSerializer, public YAMLSerializer
    {
    public:
        /* --- CONSTRUCTORS --- */
        YAMLMeshSerializer() noexcept = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<SerializedMesh> Serialize(const MeshSerializeInfo& serializeInfo, MeshID& outID) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetSignature GetSignature() const noexcept override { return { .format = { 'Y', 'A' }, .type = { 'M', 'S' } }; }
        [[nodiscard]] AssetVersion GetVersion() const noexcept override { return AssetVersion({ 1, 0, 0 }); }

        /* --- COPY SEMANTICS --- */
        YAMLMeshSerializer(const YAMLMeshSerializer&) = delete;
        YAMLMeshSerializer& operator=(const YAMLMeshSerializer&) = delete;

        /* --- MOVE SEMANTICS --- */
        YAMLMeshSerializer(YAMLMeshSerializer&&) noexcept = default;
        YAMLMeshSerializer& operator=(YAMLMeshSerializer&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~YAMLMeshSerializer() noexcept override = default;

    };

}
