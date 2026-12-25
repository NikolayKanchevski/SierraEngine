//
// Created by Nikolay Kanchevski on 25.11.26.
//

#pragma once

#include "../../Core/API.h"

#include "Mesh.h"
#include "MeshBounds.h"

namespace SierraEngine
{

    struct PlaneGenerateInfo
    {
        f32 width = 1.0f;
        f32 length = 1.0f;
    };

    struct CubeGenerateInfo
    {
        f32 size = 1.0f;
    };

    struct SphereGenerateInfo
    {
        f32 radius = 0.5f;
        u32 segmentCount = 32;
        u32 ringCount = 16;
    };

    struct CylinderGenerateInfo
    {
        f32 radius = 0.5f;
        f32 height = 1.0f;
        u32 segmentCount = 32;
    };

    struct TorusGenerateInfo
    {
        f32 majorRadius = 0.5f;
        f32 minorRadius = 0.2f;
        u32 majorSegmentCount = 32;
        u32 minorSegmentCount = 16;
    };

    namespace PrimitiveGenerator
    {
        [[nodiscard]] SIERRA_ENGINE_API Mesh GeneratePlane(const PlaneGenerateInfo& generateInfo = { }, MeshBounds* outBounds = nullptr);
        [[nodiscard]] SIERRA_ENGINE_API Mesh GenerateCube(const CubeGenerateInfo& generateInfo = { }, MeshBounds* outBounds = nullptr);
        [[nodiscard]] SIERRA_ENGINE_API Mesh GenerateSphere(const SphereGenerateInfo& generateInfo = { }, MeshBounds* outBounds = nullptr);
        [[nodiscard]] SIERRA_ENGINE_API Mesh GenerateCylinder(const CylinderGenerateInfo& generateInfo = { }, MeshBounds* outBounds = nullptr);
        [[nodiscard]] SIERRA_ENGINE_API Mesh GenerateTorus(const TorusGenerateInfo& generateInfo = { }, MeshBounds* outBounds = nullptr);
    }

}
