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
        MeshCompression compression = MeshCompression::None;
        MeshBounds bounds = { };
    };

    struct ImportedMesh
    {
        MeshID ID = { };
        AssetHeader header = { };
        AssetMetadata metadata = { };
        MeshSettings settings = { };

        MeshProperties properties = { };
        std::vector<Vertex> vertices = { };
        std::vector<u32> indices = { };
    };

    class SIERRA_ENGINE_API MeshImporter : public virtual AssetImporter
    {
    public:
        /* --- CONSTANTS --- */
        constexpr static AssetTypeSignature TYPE_SIGNATURE = { 'M', 'S' };

        /* --- POLLING METHODS --- */
        [[nodiscard]] virtual std::optional<MeshID> ImportID() const = 0;
        [[nodiscard]] virtual std::optional<AssetMetadata> ImportMetadata() const = 0;
        [[nodiscard]] virtual std::optional<ImportedMesh> Import(Sierra::Stream& blob) const = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetTypeSignature GetTypeSignature() const override { return TYPE_SIGNATURE; }

    protected:
        /* --- CONSTRUCTORS --- */
        MeshImporter() = default;

        /* --- POLLING METHODS --- */
        Sierra::StreamResult ImportBlob(Sierra::Stream& blob, const MeshProperties& properties, u32 vertexCount, std::vector<Vertex>& outVertices, u32 indexCount, std::vector<u32>& outIndices) const;

    };

}
