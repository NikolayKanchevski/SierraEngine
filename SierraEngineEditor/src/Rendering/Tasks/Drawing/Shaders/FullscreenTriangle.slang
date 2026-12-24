//
// Created by Nikolay Kanchevski on 12.3.26.
//

#pragma once

#include <SierraEngine/SierraEngine.slang>

struct VertexOutput
{
    f32x4 position : SV_Position;
};

// Drawn with three vertices and no vertex buffer, as a single triangle, with corners at (-1, -1), (3, -1) and (-1, 3), covers the whole screen
[shader("vertex")]
VertexOutput vertexMain(const u32 vertexIndex : SV_VulkanVertexID)
{
    VertexOutput output;
    output.position = f32x4(f32x2((vertexIndex << 1) & 2, vertexIndex & 2) * 2.0 - 1.0, 0.0, 1.0);
    return output;
}