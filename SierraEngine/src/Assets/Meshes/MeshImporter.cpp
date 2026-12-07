//
// Created by Nikolay Kanchevski on 6.12.26.
//

#include "MeshImporter.h"

namespace SierraEngine
{

    namespace
    {
        [[nodiscard]] Sierra::StreamResult ImportRawBlob(Sierra::Stream& blob, const MeshProperties& properties, std::vector<Vertex>& outVertices, std::vector<uint32>& outIndices) noexcept
        {
            outVertices.resize(properties.vertexCount);
            if (const Sierra::StreamResult result = blob.Read({ reinterpret_cast<uint8*>(outVertices.data()), outVertices.size() * sizeof(Vertex) }); result != Sierra::StreamResult::Success)
                return result;

            outIndices.resize(properties.indexCount);
            if (const Sierra::StreamResult result = blob.Read({ reinterpret_cast<uint8*>(outIndices.data()), outIndices.size() * sizeof(uint32) }); result != Sierra::StreamResult::Success)
                return result;

            return Sierra::StreamResult::Success;
        }

        [[nodiscard]] Sierra::StreamResult ImportCompressedBlob(Sierra::Stream& blob, const MeshProperties& properties, std::vector<Vertex>& outVertices, std::vector<uint32>& outIndices) noexcept
        {
            APP_ERROR("Unimplemented");
            return Sierra::StreamResult::Unknown;
        }
    }

    /* --- POLLING METHODS --- */

    Sierra::StreamResult MeshImporter::ImportBlob(Sierra::Stream& blob, const MeshProperties& properties, std::vector<Vertex>& outVertices, std::vector<uint32>& outIndices) const
    {
        if (properties.compression == MeshCompression::None)
            return ImportRawBlob(blob, properties, outVertices, outIndices);

        return ImportCompressedBlob(blob, properties, outVertices, outIndices);
    }

}
