//
// Created by Nikolay Kanchevski on 03.12.26.
//

#include "SierraEngine.slang"

// Positions are in clip space, so the triangle is drawn fixed on screen
static const float3 POSITIONS[3] =
{
    float3( 0.0,  0.5, 0.5), // Top
    float3(-0.5, -0.5, 0.5), // Bottom left
    float3( 0.5, -0.5, 0.5)  // Bottom right
};

static const float3 COLORS[3] =
{
    float3(0.92, 0.25, 0.20), // Red
    float3(0.20, 0.78, 0.35), // Green
    float3(0.04, 0.52, 1.00)  // Blue
};

struct VertexOutput
{
    float4 position : SV_Position;
    [[vk::location(0)]] float3 color;
};

[shader("vertex")]
VertexOutput vertexMain(const uint vertexIndex : SV_VulkanVertexID)
{
    VertexOutput output;
    output.position = float4(POSITIONS[vertexIndex], 1.0);
    output.color = COLORS[vertexIndex];
    return output;
}

[shader("fragment")]
float4 fragmentMain(const VertexOutput input) : SV_Target
{
    return float4(input.color, 1.0);
}
