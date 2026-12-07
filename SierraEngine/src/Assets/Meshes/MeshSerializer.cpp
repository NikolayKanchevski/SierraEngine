//
// Created by Nikolay Kanchevski on 6.12.26.
//

#include "MeshSerializer.h"

namespace SierraEngine
{

    namespace
    {
        [[nodiscard]] Sierra::StreamResult SerializeRawBlob(Sierra::Stream& stream, const std::span<const Vertex> vertices, const std::span<const uint32> indices)
        {
            if (const Sierra::StreamResult result = stream.Write({ reinterpret_cast<const uint8*>(vertices.data()), sizeof(Vertex) * vertices.size() }); result != Sierra::StreamResult::Success)
                return result;

            if (const Sierra::StreamResult result = stream.Write({ reinterpret_cast<const uint8*>(indices.data()), sizeof(uint32) * indices.size() }); result != Sierra::StreamResult::Success)
                return result;

            return Sierra::StreamResult::Success;
        }

        [[nodiscard]] Sierra::StreamResult SerializeCompressedBlob(Sierra::Stream& stream, const std::span<const Vertex> vertices, const std::span<const uint32> indices)
        {
            APP_ERROR("Unimplemented");
            return Sierra::StreamResult::Unknown;
        }
    }

    /* --- POLLING METHODS --- */

    std::optional<Mesh> MeshSerializer::OptimizeGeometry(const MeshSerializeInfo& serializeInfo) const
    {
        if (serializeInfo.optimizer == nullptr) return std::nullopt;

        std::optional<Mesh> mesh = serializeInfo.optimizer->Optimize({ .vertices = serializeInfo.vertices, .indices = serializeInfo.indices });
        if (!mesh.has_value()) APP_WARNING("Could not optimize mesh [{0}], writing its geometry unoptimized instead", serializeInfo.metadata.name);

        return mesh;
    }

    Sierra::StreamResult MeshSerializer::SerializeBlob(Sierra::Stream& blob, const MeshSerializeInfo& serializeInfo, const std::span<const Vertex> vertices, const std::span<const uint32> indices) const
    {
        if (serializeInfo.compressionSettings.compression == MeshCompression::None)
            return SerializeRawBlob(blob, vertices, indices);

        return SerializeCompressedBlob(blob, vertices, indices);
    }

    /* --- GETTER METHODS --- */

    size MeshSerializer::GetMeshMemorySize(const std::span<const Vertex> vertices, const std::span<const uint32> indices) const noexcept
    {
        return (sizeof(Vertex) * vertices.size()) + (sizeof(uint32) * indices.size());
    }

}
