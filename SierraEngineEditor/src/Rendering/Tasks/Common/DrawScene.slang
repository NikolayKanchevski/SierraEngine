//
// Created by Nikolay Kanchevski on 03.12.26.
//

#pragma once

static const uint MAX_VIEW_COUNT = 16;
static const uint MAX_MESH_COUNT = 1024;
static const uint MAX_MATERIAL_COUNT = 256;
static const uint MAX_DIRECTIONAL_LIGHT_COUNT = 4;
static const uint MAX_POINT_LIGHT_COUNT = 16;

static const uint NO_ENTITY_ID = 0xFFFFFFFF;
static const uint NO_SKYBOX_IMAGE_ID = 0xFFFFFFFF;
static const uint NO_MATERIAL_IMAGE_ID = 0xFFFFFFFF;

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

    uint ID;
    uint materialIndex;
    uint2 _;
};

struct MaterialData
{
    float3 albedoTint;
    uint albedoImageID;

    float shininess;
    uint specularImageID;
    uint normalImageID;
    uint samplerID;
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

struct SceneStorageBuffer
{
    uint viewCount = 0;
    uint meshCount = 0;
    uint materialCount = 0;
    uint directionalLightCount = 0;
    uint pointLightCount = 0;

    uint skyboxImageID = NO_SKYBOX_IMAGE_ID; // Equirectangular image
    uint skyboxSamplerID = 0;
    uint _;

    ViewData[MAX_VIEW_COUNT] views;
    MeshData[MAX_MESH_COUNT] meshes;
    MaterialData[MAX_MATERIAL_COUNT] materials;
    DirectionalLightData[MAX_DIRECTIONAL_LIGHT_COUNT] directionalLights;
    PointLightData[MAX_POINT_LIGHT_COUNT] pointLights;
};
// Each buffer holds a single scene, which shaders read at element [0]
SIERRA_READ_ONLY_STORAGE_BUFFERS(SceneStorageBuffer, sceneStorageBuffers);
