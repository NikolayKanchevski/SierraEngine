//
// Created by Nikolay Kanchevski on 25.12.26.
//

#include "TangentGenerator.h"

#include <meshoptimizer.h>

namespace SierraEngine
{

    /* --- POLLING METHODS --- */

    void TangentGenerator::Generate(Mesh& outMesh)
    {
        const std::span<const Vertex> vertices = outMesh.vertices;
        const std::span<const u32> indices = outMesh.indices;

        if (vertices.empty() || indices.empty() || indices.size() % 3 != 0)
        {
            APP_WARNING("Could not generate tangents for mesh, as its geometry does not form a valid triangle list");
            return;
        }

        // Normal maps are baked with MikkTSpace, so tangents must be generated the same way for them to line up
        std::vector<f32x4> cornerTangents(indices.size());
        meshopt_generateTangents(&cornerTangents.data()->x, indices.data(), indices.size(), &vertices.data()->position.x, vertices.size(), sizeof(Vertex), &vertices.data()->normal.x, sizeof(Vertex), &vertices.data()->UV.x, sizeof(Vertex), meshopt_TangentCompatible);

        // Tangents come per triangle corner, so corners are split out and welded back together, which keeps apart vertices whose tangents differ (such as on mirrored UV seams)
        std::vector<Vertex> corners(indices.size());
        for (size i = 0; i < indices.size(); i++)
        {
            corners[i] = vertices[indices[i]];

            // MikkTSpace points bitangents towards increasing V, which is down the image when UVs start at its top, while normal maps store green as up
            corners[i].tangent = f32x4(f32x3(cornerTangents[i]), -cornerTangents[i].w);
        }

        std::vector<u32> remap(corners.size());
        const size vertexCount = meshopt_generateVertexRemap(remap.data(), nullptr, corners.size(), corners.data(), corners.size(), sizeof(Vertex));

        outMesh.vertices.resize(vertexCount);
        meshopt_remapIndexBuffer(outMesh.indices.data(), nullptr, corners.size(), remap.data());
        meshopt_remapVertexBuffer(outMesh.vertices.data(), corners.data(), corners.size(), sizeof(Vertex), remap.data());
    }

}
