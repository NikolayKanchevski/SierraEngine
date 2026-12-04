//
// Created by Nikolay Kanchevski on 03.12.26.
//

#pragma once

static const uint MAX_VIEW_COUNT = 16;
static const uint MAX_MESH_COUNT = 1024;
static const uint MAX_DIRECTIONAL_LIGHT_COUNT = 4;
static const uint MAX_POINT_LIGHT_COUNT = 16;

struct ViewData
{
    float4x4 viewProjection = { };
    float4x4 inverseViewProjection = { };

    uint width = 0;
    uint height = 0;
    float texelWidth = 0.0;
    float texelHeight = 0.0;

    float3 position = { };
    uint _;
};

struct MeshData
{
    float4x4 model;

    float3 albedoColor;
    uint ID;

    float shininess;
    float specularStrength;
    float2 _;
};

struct DirectionalLightData
{
    float3 direction;
    float intensity;

    float3 color;
};

struct PointLightData
{
    float3 position;
    float radius;

    float3 color;
    float intensity;
};

struct SceneUniformBuffer
{
    uint viewCount = 0;
    uint meshCount = 0;
    uint directionalLightCount = 0;
    uint pointLightCount = 0;

    ViewData[MAX_VIEW_COUNT] views;
    MeshData[MAX_MESH_COUNT] meshes;
    DirectionalLightData[MAX_DIRECTIONAL_LIGHT_COUNT] directionalLights;
    PointLightData[MAX_POINT_LIGHT_COUNT] pointLights;
};
SIERRA_UNIFORM_BUFFERS(SceneUniformBuffer, sceneUniformBuffers);
