//
// Created by Nikolay Kanchevski on 25.11.26.
//

#include "PrimitiveGenerator.h"

#include "../../Assets/Meshes/TangentGenerator.h"

namespace SierraEngine
{

    namespace
    {
        [[nodiscard]] f32x3 GetAzimuthDirection(const f32 angle)
        {
            return { glm::cos(angle), 0.0f, -glm::sin(angle) };
        }

        void AppendQuad(Mesh& mesh, const f32x3 center, const f32x3 right, const f32x3 up)
        {
            const u32 firstVertex = static_cast<u32>(mesh.vertices.size());
            const f32x3 normal = glm::normalize(glm::cross(right, up));

            mesh.vertices.insert(mesh.vertices.end(), {
                Vertex { .position = center - right - up, .normal = normal, .UV = { 0.0f, 1.0f } },
                Vertex { .position = center + right - up, .normal = normal, .UV = { 1.0f, 1.0f } },
                Vertex { .position = center + right + up, .normal = normal, .UV = { 1.0f, 0.0f } },
                Vertex { .position = center - right + up, .normal = normal, .UV = { 0.0f, 0.0f } }
            });
            mesh.indices.insert(mesh.indices.end(), { firstVertex, firstVertex + 1, firstVertex + 2, firstVertex, firstVertex + 2, firstVertex + 3 });
        }

        void AppendDisk(Mesh& mesh, const f32 radius, const f32 height, const u32 segmentCount, const bool facingUp)
        {
            const u32 centerVertex = static_cast<u32>(mesh.vertices.size());
            const f32x3 normal = { 0.0f, facingUp ? 1.0f : -1.0f, 0.0f };

            mesh.vertices.push_back({ .position = { 0.0f, height, 0.0f }, .normal = normal, .UV = { 0.5f, 0.5f } });
            for (u32 segment = 0; segment <= segmentCount; segment++)
            {
                const f32x3 direction = GetAzimuthDirection(static_cast<f32>(segment) / static_cast<f32>(segmentCount) * glm::two_pi<f32>());
                mesh.vertices.push_back({ .position = direction * radius + f32x3(0.0f, height, 0.0f), .normal = normal, .UV = { 0.5f + 0.5f * direction.x, 0.5f + 0.5f * (facingUp ? direction.z : -direction.z) } });

                if (segment == 0) continue;
                const u32 currentVertex = centerVertex + 1 + segment;
                if (facingUp) mesh.indices.insert(mesh.indices.end(), { centerVertex, currentVertex - 1, currentVertex });
                else mesh.indices.insert(mesh.indices.end(), { centerVertex, currentVertex, currentVertex - 1 });
            }
        }

        // Expects rows of columnCount + 1 vertices, which go right and then down when viewed from outside
        void AppendGridIndices(Mesh& mesh, const u32 columnCount, const u32 rowCount, const bool closedPoles = false)
        {
            for (u32 row = 0; row < rowCount; row++)
            {
                for (u32 column = 0; column < columnCount; column++)
                {
                    const u32 topLeft = row * (columnCount + 1) + column;
                    const u32 bottomLeft = topLeft + columnCount + 1;

                    if (!closedPoles || row != rowCount - 1) mesh.indices.insert(mesh.indices.end(), { topLeft, bottomLeft, bottomLeft + 1 });
                    if (!closedPoles || row != 0) mesh.indices.insert(mesh.indices.end(), { topLeft, bottomLeft + 1, topLeft + 1 });
                }
            }
        }

        void WriteBounds(MeshBounds* outBounds, const f32x3 extents, const f32 radius)
        {
            if (outBounds == nullptr)
                return;

            *outBounds =
            {
                .center = { 0.0f, 0.0f, 0.0f },
                .radius = radius,
                .extents = extents
            };
        }
    }

    Mesh PrimitiveGenerator::GeneratePlane(const PlaneGenerateInfo& generateInfo, MeshBounds* outBounds)
    {
        Mesh mesh = { };
        AppendQuad(mesh, { 0.0f, 0.0f, 0.0f }, { generateInfo.width * 0.5f, 0.0f, 0.0f }, { 0.0f, 0.0f, -generateInfo.length * 0.5f });

        const f32x3 extents = { generateInfo.width * 0.5f, 0.0f, generateInfo.length * 0.5f };
        WriteBounds(outBounds, extents, glm::length(extents));

        TangentGenerator::Generate(mesh);
        return mesh;
    }

    Mesh PrimitiveGenerator::GenerateCube(const CubeGenerateInfo& generateInfo, MeshBounds* outBounds)
    {
        const f32 halfSize = generateInfo.size * 0.5f;

        Mesh mesh = { };
        AppendQuad(mesh, {  halfSize, 0.0f, 0.0f }, { 0.0f, 0.0f, -halfSize }, { 0.0f, halfSize, 0.0f });
        AppendQuad(mesh, { -halfSize, 0.0f, 0.0f }, { 0.0f, 0.0f,  halfSize }, { 0.0f, halfSize, 0.0f });
        AppendQuad(mesh, { 0.0f,  halfSize, 0.0f }, { halfSize, 0.0f, 0.0f }, { 0.0f, 0.0f, -halfSize });
        AppendQuad(mesh, { 0.0f, -halfSize, 0.0f }, { halfSize, 0.0f, 0.0f }, { 0.0f, 0.0f,  halfSize });
        AppendQuad(mesh, { 0.0f, 0.0f,  halfSize }, {  halfSize, 0.0f, 0.0f }, { 0.0f, halfSize, 0.0f });
        AppendQuad(mesh, { 0.0f, 0.0f, -halfSize }, { -halfSize, 0.0f, 0.0f }, { 0.0f, halfSize, 0.0f });

        WriteBounds(outBounds, f32x3(halfSize), glm::length(f32x3(halfSize)));
        TangentGenerator::Generate(mesh);

        return mesh;
    }

    Mesh PrimitiveGenerator::GenerateSphere(const SphereGenerateInfo& generateInfo, MeshBounds* outBounds)
    {
        const u32 segmentCount = glm::max(generateInfo.segmentCount, 3U);
        const u32 ringCount = glm::max(generateInfo.ringCount, 2U);

        Mesh mesh = { };
        mesh.vertices.reserve(static_cast<size>(segmentCount + 1) * (ringCount + 1));
        for (u32 ring = 0; ring <= ringCount; ring++)
        {
            const f32 v = static_cast<f32>(ring) / static_cast<f32>(ringCount);
            const f32 polarAngle = v * glm::pi<f32>();

            for (u32 segment = 0; segment <= segmentCount; segment++)
            {
                const f32 u = static_cast<f32>(segment) / static_cast<f32>(segmentCount);
                const f32x3 normal = GetAzimuthDirection(u * glm::two_pi<f32>()) * glm::sin(polarAngle) + f32x3(0.0f, glm::cos(polarAngle), 0.0f);
                mesh.vertices.push_back({ .position = normal * generateInfo.radius, .normal = normal, .UV = { u, v } });
            }
        }

        AppendGridIndices(mesh, segmentCount, ringCount, true);
        WriteBounds(outBounds, f32x3(generateInfo.radius), generateInfo.radius);

        TangentGenerator::Generate(mesh);
        return mesh;
    }

    Mesh PrimitiveGenerator::GenerateCylinder(const CylinderGenerateInfo& generateInfo, MeshBounds* outBounds)
    {
        const u32 segmentCount = glm::max(generateInfo.segmentCount, 3U);
        const f32 halfHeight = generateInfo.height * 0.5f;

        Mesh mesh = { };
        for (u32 row = 0; row <= 1; row++)
        {
            for (u32 segment = 0; segment <= segmentCount; segment++)
            {
                const f32 u = static_cast<f32>(segment) / static_cast<f32>(segmentCount);
                const f32x3 normal = GetAzimuthDirection(u * glm::two_pi<f32>());
                mesh.vertices.push_back({ .position = normal * generateInfo.radius + f32x3(0.0f, row == 0 ? halfHeight : -halfHeight, 0.0f), .normal = normal, .UV = { u, static_cast<f32>(row) } });
            }
        }
        AppendGridIndices(mesh, segmentCount, 1);

        AppendDisk(mesh, generateInfo.radius, halfHeight, segmentCount, true);
        AppendDisk(mesh, generateInfo.radius, -halfHeight, segmentCount, false);

        WriteBounds(outBounds, { generateInfo.radius, halfHeight, generateInfo.radius }, glm::length(f32x2(generateInfo.radius, halfHeight)));
        TangentGenerator::Generate(mesh);
        return mesh;
    }

    Mesh PrimitiveGenerator::GenerateTorus(const TorusGenerateInfo& generateInfo, MeshBounds* outBounds)
    {
        const u32 majorSegmentCount = glm::max(generateInfo.majorSegmentCount, 3U);
        const u32 minorSegmentCount = glm::max(generateInfo.minorSegmentCount, 3U);

        Mesh mesh = { };
        mesh.vertices.reserve(static_cast<size>(majorSegmentCount + 1) * (minorSegmentCount + 1));
        for (u32 minorSegment = 0; minorSegment <= minorSegmentCount; minorSegment++)
        {
            const f32 v = static_cast<f32>(minorSegment) / static_cast<f32>(minorSegmentCount);
            const f32 tubeAngle = v * glm::two_pi<f32>();

            for (u32 majorSegment = 0; majorSegment <= majorSegmentCount; majorSegment++)
            {
                const f32 u = static_cast<f32>(majorSegment) / static_cast<f32>(majorSegmentCount);
                const f32x3 direction = GetAzimuthDirection(u * glm::two_pi<f32>());
                const f32x3 normal = direction * glm::cos(tubeAngle) - f32x3(0.0f, glm::sin(tubeAngle), 0.0f);
                mesh.vertices.push_back({ .position = direction * generateInfo.majorRadius + normal * generateInfo.minorRadius, .normal = normal, .UV = { u, v } });
            }
        }

        AppendGridIndices(mesh, majorSegmentCount, minorSegmentCount);

        const f32 outerRadius = generateInfo.majorRadius + generateInfo.minorRadius;
        WriteBounds(outBounds, { outerRadius, generateInfo.minorRadius, outerRadius }, outerRadius);

        TangentGenerator::Generate(mesh);
        return mesh;
    }

}