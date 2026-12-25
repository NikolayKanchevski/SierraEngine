//
// Created by Nikolay Kanchevski on 6.12.26.
//

#include "MeshImporter.h"

namespace SierraEngine
{

    namespace
    {
        Sierra::StreamResult ImportRawBlob(Sierra::Stream& blob, const u32 vertexCount, std::vector<Vertex>& outVertices, const u32 indexCount, std::vector<u32>& outIndices)
        {
            outVertices.resize(vertexCount);
            if (const Sierra::StreamResult result = blob.Read({ reinterpret_cast<u8*>(outVertices.data()), outVertices.size() * sizeof(Vertex) }); result != Sierra::StreamResult::Success)
                return result;

            outIndices.resize(indexCount);
            if (const Sierra::StreamResult result = blob.Read({ reinterpret_cast<u8*>(outIndices.data()), outIndices.size() * sizeof(u32) }); result != Sierra::StreamResult::Success)
                return result;

            return Sierra::StreamResult::Success;
        }

        Sierra::StreamResult ImportCompressedBlob(Sierra::Stream&, const MeshProperties&, const u32, std::vector<Vertex>&, const u32, std::vector<u32>&)
        {
            APP_ERROR("Unimplemented");
            return Sierra::StreamResult::Unknown;
        }
    }

    /* --- POLLING METHODS --- */

    Sierra::StreamResult MeshImporter::ImportBlob(Sierra::Stream& blob, const MeshProperties& properties, const u32 vertexCount, std::vector<Vertex>& outVertices, const u32 indexCount, std::vector<u32>& outIndices) const
    {
        if (properties.compression == MeshCompression::None)
            return ImportRawBlob(blob, vertexCount, outVertices, indexCount, outIndices);

        return ImportCompressedBlob(blob, properties, vertexCount, outVertices, indexCount, outIndices);
    }

}
