//
// Created by Nikolay Kanchevski on 6.12.26.
//

#pragma once

#include "../AssetSerializer.h"

#include "MeshOptimizer.h"
#include "../AssetMetadata.h"

namespace SierraEngine
{

    struct MeshSettings
    {

    };

    enum class MeshCompression : uint8
    {
        None
    };

    struct MeshCompressionSettings
    {
        MeshCompression compression = MeshCompression::None;
    };

    struct MeshSerializeInfo
    {
        AssetMetadata metadata = { };
        MeshSettings settings = { };

        MeshCompressionSettings compressionSettings = { };
        const MeshOptimizer* optimizer = nullptr;

        std::span<const Vertex> vertices = { };
        std::span<const uint32> indices = { };
    };

    using SerializedMesh = SerializedAsset;

    class SIERRA_ENGINE_API MeshSerializer : public virtual AssetSerializer
    {
    public:
        /* --- CONSTANTS METHODS --- */
        constexpr static AssetTypeSignature TYPE_SIGNATURE = { 'M', 'S' };

        /* --- POLLING METHODS --- */
        [[nodiscard]] virtual std::optional<SerializedMesh> Serialize(const MeshSerializeInfo& serializeInfo, MeshID& outID) const = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetTypeSignature GetTypeSignature() const noexcept override { return TYPE_SIGNATURE; }

        /* --- COPY SEMANTICS --- */
        MeshSerializer(const MeshSerializer&) = delete;
        MeshSerializer& operator=(const MeshSerializer&) = delete;

        /* --- DESTRUCTOR --- */
        ~MeshSerializer() noexcept override = default;

    protected:
        /* --- CONSTRUCTORS --- */
        MeshSerializer() noexcept = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<Mesh> OptimizeGeometry(const MeshSerializeInfo& serializeInfo) const;
        [[nodiscard]] Sierra::StreamResult SerializeBlob(Sierra::Stream& blob, const MeshSerializeInfo& serializeInfo, std::span<const Vertex> vertices, std::span<const uint32> indices) const;

        /* --- GETTER METHODS --- */
        [[nodiscard]] size GetMeshMemorySize(std::span<const Vertex> vertices, std::span<const uint32> indices) const noexcept;

        /* --- MOVE SEMANTICS --- */
        MeshSerializer(MeshSerializer&&) noexcept = default;
        MeshSerializer& operator=(MeshSerializer&&) noexcept = default;

    };

}
