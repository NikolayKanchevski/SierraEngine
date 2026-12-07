//
// Created by Nikolay Kanchevski on 6.12.26.
//

#pragma once

#include "../AssetImporter.h"

#include "MeshSerializer.h"

namespace SierraEngine
{

    struct MeshProperties
    {
        uint32 vertexCount = 0;
        uint32 indexCount = 0;
        MeshCompression compression = MeshCompression::None;
    };

    struct ImportedMesh
    {
        MeshID ID = { };
        AssetHeader header = { };
        AssetMetadata metadata = { };
        MeshSettings settings = { };

        MeshProperties properties = { };
        std::vector<Vertex> vertices = { };
        std::vector<uint32> indices = { };
    };

    class SIERRA_ENGINE_API MeshImporter : public virtual AssetImporter
    {
    public:
        /* --- CONSTANTS METHODS --- */
        constexpr static AssetTypeSignature TYPE_SIGNATURE = { 'M', 'S' };

        /* --- POLLING METHODS --- */
        [[nodiscard]] virtual std::optional<MeshID> ImportID() const = 0;
        [[nodiscard]] virtual std::optional<AssetMetadata> ImportMetadata() const = 0;
        [[nodiscard]] virtual std::optional<ImportedMesh> Import(Sierra::Stream& blob) const = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetTypeSignature GetTypeSignature() const noexcept override { return TYPE_SIGNATURE; }

        /* --- COPY SEMANTICS --- */
        MeshImporter(const MeshImporter&) = delete;
        MeshImporter& operator=(const MeshImporter&) = delete;

        /* --- DESTRUCTOR --- */
        ~MeshImporter() noexcept override = default;

    protected:
        /* --- CONSTRUCTORS --- */
        MeshImporter() noexcept = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] Sierra::StreamResult ImportBlob(Sierra::Stream& blob, const MeshProperties& properties, std::vector<Vertex>& outVertices, std::vector<uint32>& outIndices) const;

        /* --- MOVE SEMANTICS --- */
        MeshImporter(MeshImporter&&) noexcept = default;
        MeshImporter& operator=(MeshImporter&&) noexcept = default;

    };

}
