//
// Created by Nikolay Kanchevski on 03.12.26.
//

#pragma once

#include <Sierra/Sierra.slang>

constexpr u32 MAX_VIEW_COUNT = 16;
constexpr u32 MAX_DIRECTIONAL_LIGHT_COUNT = 1;
constexpr u32 MAX_POINT_LIGHT_COUNT = 16;

constexpr u32 NO_ENTITY_ID = 0xFFFFFFFFu;
constexpr u32 DEFAULT_MATERIAL_INDEX = 0xFFFFFFFFu;

struct ViewData
{
    f32x4x4 viewProjection = { };
    f32x4x4 inverseViewProjection = { };

    u32 width = 0;
    u32 height = 0;
    f32 texelWidth = 0.0f;
    f32 texelHeight = 0.0f;

    f32x3 position = { };
};

struct MeshData
{
    f32x4x4 model;

    u32 ID;
    u32 materialIndex;
};

struct MaterialData
{
    f32x3 albedoTint;
    Sierra::ShaderImage2D albedoImage;

    f32 shininess;
    Sierra::ShaderImage2D specularImage;
    Sierra::ShaderImage2D normalImage;
    Sierra::ShaderSampler sampler;
};

struct DirectionalLightData
{
    f32x3 direction;
    f32 intensity;

    f32x3 color;
};

struct PointLightData
{
    f32x3 position;
    f32 radius;

    f32x3 color;
    f32 intensity;
};

struct SkyboxData
{
    Sierra::ShaderImage2D image = Sierra::NULL_IMAGE_2D; // Equirectangular image
    Sierra::ShaderSampler sampler = Sierra::NULL_SAMPLER;
};

struct SceneData
{
    Sierra::ShaderStorageBuffer meshes = Sierra::NULL_STORAGE_BUFFER; // Add template parameter for auto reading

    MaterialData defaultMaterial;
    Sierra::ShaderStorageBuffer materials = Sierra::NULL_STORAGE_BUFFER;

    SkyboxData skyboxData;

    u32 viewCount = 0;
    ViewData views[MAX_VIEW_COUNT];

    u32 pointLightCount = 0;
    PointLightData pointLights[MAX_POINT_LIGHT_COUNT];

    u32 directionalLightCount = 0;
    DirectionalLightData directionalLights[MAX_DIRECTIONAL_LIGHT_COUNT];
};