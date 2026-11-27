//
// Created by Nikolay Kanchevski on 25.11.26.
//

#pragma once

#include "Mesh.h"

namespace SierraEngine
{

    struct PlaneMeshCreateInfo
    {
        float32 width = 1.0f;
        float32 length = 1.0f;
    };

    [[nodiscard]] SIERRA_ENGINE_API Mesh CreatePlaneMesh(const PlaneMeshCreateInfo& createInfo = { });

    struct CubeMeshCreateInfo
    {
        float32 size = 1.0f;
    };

    [[nodiscard]] SIERRA_ENGINE_API Mesh CreateCubeMesh(const CubeMeshCreateInfo& createInfo = { });

    struct SphereMeshCreateInfo
    {
        float32 radius = 0.5f;
        uint32 segmentCount = 32;
        uint32 ringCount = 16;
    };

    [[nodiscard]] SIERRA_ENGINE_API Mesh CreateSphereMesh(const SphereMeshCreateInfo& createInfo = { });

    struct CylinderMeshCreateInfo
    {
        float32 radius = 0.5f;
        float32 height = 1.0f;
        uint32 segmentCount = 32;
    };

    [[nodiscard]] SIERRA_ENGINE_API Mesh CreateCylinderMesh(const CylinderMeshCreateInfo& createInfo = { });

    struct TorusMeshCreateInfo
    {
        float32 majorRadius = 0.5f;
        float32 minorRadius = 0.2f;
        uint32 majorSegmentCount = 32;
        uint32 minorSegmentCount = 16;
    };

    [[nodiscard]] SIERRA_ENGINE_API Mesh CreateTorusMesh(const TorusMeshCreateInfo& createInfo = { });

}