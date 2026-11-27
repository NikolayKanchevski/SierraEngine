//
// Created by Nikolay Kanchevski on 25.11.26.
//

#include "MeshPrimitives.h"

namespace SierraEngine
{

    namespace
    {
        [[nodiscard]] Vector3 GetAzimuthDirection(const float32 angle) noexcept
        {
            return { glm::cos(angle), 0.0f, -glm::sin(angle) };
        }

        void AppendQuad(Mesh& mesh, const Vector3 center, const Vector3 right, const Vector3 up)
        {
            const uint32 firstVertex = static_cast<uint32>(mesh.vertices.size());
            const Vector3 normal = glm::normalize(glm::cross(right, up));

            mesh.vertices.insert(mesh.vertices.end(), {
                Vertex { .position = center - right - up, .normal = normal, .UV = { 0.0f, 1.0f } },
                Vertex { .position = center + right - up, .normal = normal, .UV = { 1.0f, 1.0f } },
                Vertex { .position = center + right + up, .normal = normal, .UV = { 1.0f, 0.0f } },
                Vertex { .position = center - right + up, .normal = normal, .UV = { 0.0f, 0.0f } }
            });
            mesh.indices.insert(mesh.indices.end(), { firstVertex, firstVertex + 1, firstVertex + 2, firstVertex, firstVertex + 2, firstVertex + 3 });
        }

        void AppendDisk(Mesh& mesh, const float32 radius, const float32 height, const uint32 segmentCount, const bool facingUp)
        {
            const uint32 centerVertex = static_cast<uint32>(mesh.vertices.size());
            const Vector3 normal = { 0.0f, facingUp ? 1.0f : -1.0f, 0.0f };

            mesh.vertices.push_back({ .position = { 0.0f, height, 0.0f }, .normal = normal, .UV = { 0.5f, 0.5f } });
            for (uint32 segment = 0; segment <= segmentCount; segment++)
            {
                const Vector3 direction = GetAzimuthDirection(static_cast<float32>(segment) / static_cast<float32>(segmentCount) * glm::two_pi<float32>());
                mesh.vertices.push_back({ .position = direction * radius + Vector3(0.0f, height, 0.0f), .normal = normal, .UV = { 0.5f + 0.5f * direction.x, 0.5f + 0.5f * (facingUp ? direction.z : -direction.z) } });

                if (segment == 0) continue;
                const uint32 currentVertex = centerVertex + 1 + segment;
                if (facingUp) mesh.indices.insert(mesh.indices.end(), { centerVertex, currentVertex - 1, currentVertex });
                else mesh.indices.insert(mesh.indices.end(), { centerVertex, currentVertex, currentVertex - 1 });
            }
        }

        // Expects rows of columnCount + 1 vertices, which go right and then down when viewed from outside
        void AppendGridIndices(Mesh& mesh, const uint32 columnCount, const uint32 rowCount, const bool closedPoles = false)
        {
            for (uint32 row = 0; row < rowCount; row++)
            {
                for (uint32 column = 0; column < columnCount; column++)
                {
                    const uint32 topLeft = row * (columnCount + 1) + column;
                    const uint32 bottomLeft = topLeft + columnCount + 1;

                    if (!closedPoles || row != rowCount - 1) mesh.indices.insert(mesh.indices.end(), { topLeft, bottomLeft, bottomLeft + 1 });
                    if (!closedPoles || row != 0) mesh.indices.insert(mesh.indices.end(), { topLeft, bottomLeft + 1, topLeft + 1 });
                }
            }
        }
    }

    Mesh CreatePlaneMesh(const PlaneMeshCreateInfo& createInfo)
    {
        Mesh mesh = { };
        AppendQuad(mesh, { 0.0f, 0.0f, 0.0f }, { createInfo.width * 0.5f, 0.0f, 0.0f }, { 0.0f, 0.0f, -createInfo.length * 0.5f });
        return mesh;
    }

    Mesh CreateCubeMesh(const CubeMeshCreateInfo& createInfo)
    {
        const float32 halfSize = createInfo.size * 0.5f;

        Mesh mesh = { };
        AppendQuad(mesh, {  halfSize, 0.0f, 0.0f }, { 0.0f, 0.0f, -halfSize }, { 0.0f, halfSize, 0.0f });
        AppendQuad(mesh, { -halfSize, 0.0f, 0.0f }, { 0.0f, 0.0f,  halfSize }, { 0.0f, halfSize, 0.0f });
        AppendQuad(mesh, { 0.0f,  halfSize, 0.0f }, { halfSize, 0.0f, 0.0f }, { 0.0f, 0.0f, -halfSize });
        AppendQuad(mesh, { 0.0f, -halfSize, 0.0f }, { halfSize, 0.0f, 0.0f }, { 0.0f, 0.0f,  halfSize });
        AppendQuad(mesh, { 0.0f, 0.0f,  halfSize }, {  halfSize, 0.0f, 0.0f }, { 0.0f, halfSize, 0.0f });
        AppendQuad(mesh, { 0.0f, 0.0f, -halfSize }, { -halfSize, 0.0f, 0.0f }, { 0.0f, halfSize, 0.0f });
        return mesh;
    }

    Mesh CreateSphereMesh(const SphereMeshCreateInfo& createInfo)
    {
        const uint32 segmentCount = glm::max(createInfo.segmentCount, 3U);
        const uint32 ringCount = glm::max(createInfo.ringCount, 2U);

        Mesh mesh = { };
        mesh.vertices.reserve(static_cast<size>(segmentCount + 1) * (ringCount + 1));
        for (uint32 ring = 0; ring <= ringCount; ring++)
        {
            const float32 v = static_cast<float32>(ring) / static_cast<float32>(ringCount);
            const float32 polarAngle = v * glm::pi<float32>();

            for (uint32 segment = 0; segment <= segmentCount; segment++)
            {
                const float32 u = static_cast<float32>(segment) / static_cast<float32>(segmentCount);
                const Vector3 normal = GetAzimuthDirection(u * glm::two_pi<float32>()) * glm::sin(polarAngle) + Vector3(0.0f, glm::cos(polarAngle), 0.0f);
                mesh.vertices.push_back({ .position = normal * createInfo.radius, .normal = normal, .UV = { u, v } });
            }
        }

        AppendGridIndices(mesh, segmentCount, ringCount, true);
        return mesh;
    }

    Mesh CreateCylinderMesh(const CylinderMeshCreateInfo& createInfo)
    {
        const uint32 segmentCount = glm::max(createInfo.segmentCount, 3U);
        const float32 halfHeight = createInfo.height * 0.5f;

        Mesh mesh = { };
        for (uint32 row = 0; row <= 1; row++)
        {
            for (uint32 segment = 0; segment <= segmentCount; segment++)
            {
                const float32 u = static_cast<float32>(segment) / static_cast<float32>(segmentCount);
                const Vector3 normal = GetAzimuthDirection(u * glm::two_pi<float32>());
                mesh.vertices.push_back({ .position = normal * createInfo.radius + Vector3(0.0f, row == 0 ? halfHeight : -halfHeight, 0.0f), .normal = normal, .UV = { u, static_cast<float32>(row) } });
            }
        }
        AppendGridIndices(mesh, segmentCount, 1);

        AppendDisk(mesh, createInfo.radius, halfHeight, segmentCount, true);
        AppendDisk(mesh, createInfo.radius, -halfHeight, segmentCount, false);
        return mesh;
    }

    Mesh CreateTorusMesh(const TorusMeshCreateInfo& createInfo)
    {
        const uint32 majorSegmentCount = glm::max(createInfo.majorSegmentCount, 3U);
        const uint32 minorSegmentCount = glm::max(createInfo.minorSegmentCount, 3U);

        Mesh mesh = { };
        mesh.vertices.reserve(static_cast<size>(majorSegmentCount + 1) * (minorSegmentCount + 1));
        for (uint32 minorSegment = 0; minorSegment <= minorSegmentCount; minorSegment++)
        {
            const float32 v = static_cast<float32>(minorSegment) / static_cast<float32>(minorSegmentCount);
            const float32 tubeAngle = v * glm::two_pi<float32>();

            for (uint32 majorSegment = 0; majorSegment <= majorSegmentCount; majorSegment++)
            {
                const float32 u = static_cast<float32>(majorSegment) / static_cast<float32>(majorSegmentCount);
                const Vector3 direction = GetAzimuthDirection(u * glm::two_pi<float32>());
                const Vector3 normal = direction * glm::cos(tubeAngle) - Vector3(0.0f, glm::sin(tubeAngle), 0.0f);
                mesh.vertices.push_back({ .position = direction * createInfo.majorRadius + normal * createInfo.minorRadius, .normal = normal, .UV = { u, v } });
            }
        }

        AppendGridIndices(mesh, majorSegmentCount, minorSegmentCount);
        return mesh;
    }

}