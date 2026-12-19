//
// Created by Nikolay Kanchevski on 03.12.26.
//

#include "../../../../Sierra/include/Sierra/Sierra.slang"

#pragma once

static const u32 MAX_VIEW_COUNT = 16;
static const u32 MAX_MESH_COUNT = 1024;
static const u32 MAX_MATERIAL_COUNT = 256;
static const u32 MAX_DIRECTIONAL_LIGHT_COUNT = 4;
static const u32 MAX_POINT_LIGHT_COUNT = 16;

static const u32 NO_ENTITY_ID = 0xFFFFFFFF;
static const u32 NO_SKYBOX_IMAGE_ID = 0xFFFFFFFF;
static const u32 NO_MATERIAL_IMAGE_ID = 0xFFFFFFFF;

SIERRA_BLOCK ViewData
{
    f32x4x4 viewProjection = { };
    f32x4x4 inverseViewProjection = { };

    u32 width = 0;
    u32 height = 0;
    f32 texelWidth = 0.0f;
    f32 texelHeight = 0.0f;

    f32x3 position = { };
};

SIERRA_BLOCK MeshData
{
    f32x4x4 model;

    u32 ID;
    u32 materialIndex;
};

SIERRA_BLOCK MaterialData
{
    f32x3 albedoTint;
    u32 albedoImageID;

    f32 shininess;
    u32 specularImageID;
    u32 normalImageID;
    u32 samplerID;
};

SIERRA_BLOCK DirectionalLightData
{
    f32x3 direction;
    f32 intensity;

    f32x3 color;
};

SIERRA_BLOCK PointLightData
{
    f32x3 position;
    f32 radius;

    f32x3 color;
    f32 intensity;
};

SIERRA_BLOCK SceneStorageBuffer
{
    u32 viewCount = 0;
    u32 meshCount = 0;
    u32 materialCount = 0;
    u32 directionalLightCount = 0;
    u32 pointLightCount = 0;
    u32 skyboxImageID = NO_SKYBOX_IMAGE_ID; // Equirectangular image
    u32 skyboxSamplerID = 0;

    ViewData views[MAX_VIEW_COUNT];
    MeshData meshes[MAX_MESH_COUNT];
    MaterialData materials[MAX_MATERIAL_COUNT];
    DirectionalLightData directionalLights[MAX_DIRECTIONAL_LIGHT_COUNT];
    PointLightData pointLights[MAX_POINT_LIGHT_COUNT];
    bool a;
};
SIERRA_READ_ONLY_STORAGE_BUFFERS(SceneStorageBuffer, sceneStorageBuffers);
