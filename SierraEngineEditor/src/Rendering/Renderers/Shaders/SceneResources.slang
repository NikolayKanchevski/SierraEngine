#ifndef SCENE_RESOURCES_SLANG
#define SCENE_RESOURCES_SLANG

#include "Sierra/Sierra.slang"

static const uint32 MAX_OBJECT_COUNT = 1024;
static const uint32 MAX_VIEW_COUNT = 16;
static const uint32 MAX_DIRECTIONAL_LIGHT_COUNT = 4;
static const uint32 MAX_POINT_LIGHT_COUNT = 16;

struct ObjectData
{
    float4x4 model;
    float3 albedoColor;
    float32 shininess;
    float32 specularStrength;
};

struct ViewData
{
    float4x4 viewProjection;
    float4x4 inverseViewProjection;
    float3 position;
};

struct DirectionalLightData
{
    float3 direction; // Direction light travels in
    float32 intensity;
    float3 color;
};

struct PointLightData
{
    float3 position;
    float32 radius;
    float3 color;
    float32 intensity;
};

struct SceneUniformBuffer
{
    uint32 objectCount;
    uint32 viewCount;
    uint32 directionalLightCount;
    uint32 pointLightCount;

    ObjectData objects[MAX_OBJECT_COUNT];
    ViewData views[MAX_VIEW_COUNT];
    DirectionalLightData directionalLights[MAX_DIRECTIONAL_LIGHT_COUNT];
    PointLightData pointLights[MAX_POINT_LIGHT_COUNT];
};
SIERRA_UNIFORM_BUFFERS(SceneUniformBuffer, sceneUniformBuffers);

#endif
