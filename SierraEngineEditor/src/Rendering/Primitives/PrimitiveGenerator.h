//
// Created by Nikolay Kanchevski on 25.11.26.
//

#pragma once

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

    namespace PrimitiveGenerator
    {
        [[nodiscard]] Mesh GeneratePlane(const PlaneGenerateInfo& generateInfo = { });
        [[nodiscard]] Mesh GenerateCube(const CubeGenerateInfo& generateInfo = { });
        [[nodiscard]] Mesh GenerateSphere(const SphereGenerateInfo& generateInfo = { });
        [[nodiscard]] Mesh GenerateCylinder(const CylinderGenerateInfo& generateInfo = { });
        [[nodiscard]] Mesh GenerateTorus(const TorusGenerateInfo& generateInfo = { });
    }

}