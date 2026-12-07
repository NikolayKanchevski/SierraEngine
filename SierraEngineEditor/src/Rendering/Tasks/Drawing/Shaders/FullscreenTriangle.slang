//
// Created by Nikolay Kanchevski on 12.3.26.
//

#pragma once

struct VertexOutput
{
    float4 position : SV_Position;
};

// Drawn with three vertices and no vertex buffer, as a single triangle, with corners at (-1, -1), (3, -1) and (-1, 3), covers the whole screen
[shader("vertex")]
VertexOutput vertexMain(const uint vertexIndex : SV_VulkanVertexID)
{
    VertexOutput output;
    output.position = float4(float2((vertexIndex << 1) & 2, vertexIndex & 2) * 2.0 - 1.0, 0.0, 1.0);
    return output;
}