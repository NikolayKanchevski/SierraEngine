//
// Created by Nikolay Kanchevski on 25.11.26.
//

#pragma once

#include <SierraEngine/src/Assets/AssetID.h>
#include <SierraEngine/src/Rendering/Primitives/Mesh.h>

namespace SierraEngine
{

    struct PlaneGenerateInfo
    {
        float32 width = 1.0f;
        float32 length = 1.0f;
    };

    struct CubeGenerateInfo
    {
        float32 size = 1.0f;
    };

    struct SphereGenerateInfo
    {
        float32 radius = 0.5f;
        uint32 segmentCount = 32;
        uint32 ringCount = 16;
    };

    struct CylinderGenerateInfo
    {
        float32 radius = 0.5f;
        float32 height = 1.0f;
        uint32 segmentCount = 32;
    };

    struct TorusGenerateInfo
    {
        float32 majorRadius = 0.5f;
        float32 minorRadius = 0.2f;
        uint32 majorSegmentCount = 32;
        uint32 minorSegmentCount = 16;
    };

    // Primitives are generated rather than imported, so each has a fixed ID scenes can reference it by
    namespace PrimitiveMeshID
    {
        constexpr MeshID PLANE = MeshID(1);
        constexpr MeshID CUBE = MeshID(2);
        constexpr MeshID SPHERE = MeshID(3);
        constexpr MeshID CYLINDER = MeshID(4);
        constexpr MeshID TORUS = MeshID(5);
    }

    namespace PrimitiveGenerator
    {
        [[nodiscard]] Mesh GeneratePlane(const PlaneGenerateInfo& generateInfo = { });
        [[nodiscard]] Mesh GenerateCube(const CubeGenerateInfo& generateInfo = { });
        [[nodiscard]] Mesh GenerateSphere(const SphereGenerateInfo& generateInfo = { });
        [[nodiscard]] Mesh GenerateCylinder(const CylinderGenerateInfo& generateInfo = { });
        [[nodiscard]] Mesh GenerateTorus(const TorusGenerateInfo& generateInfo = { });
    }

}