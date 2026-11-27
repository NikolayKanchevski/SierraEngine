#include "Sierra/Sierra.slang"

// Must match the constant and the layouts of the structs with the same names in DeferredRenderer.cpp
static const uint32 MAX_POINT_LIGHT_COUNT = 10;

struct PointLightData
{
    float4 positionRadius;
    float4 color; // Premultiplied by intensity
};

struct UniformBuffer
{
    float4x4 viewProjection;
    float4x4 inverseViewProjection;
    float4 cameraPosition;
    float4 directionalLightDirection; // Direction light travels in
    float4 directionalLightColor; // Premultiplied by intensity
    float4 ambientColor;
    float32 exposure;
    uint32 pointLightCount;
    PointLightData pointLights[MAX_POINT_LIGHT_COUNT];
};
SIERRA_UNIFORM_BUFFERS(UniformBuffer, uniformBuffers);
