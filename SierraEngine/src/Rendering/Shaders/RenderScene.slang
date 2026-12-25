//
// Created by Nikolay Kanchevski on 03.12.26.
//

#pragma once

#include <Sierra/Sierra.slang>
#include "../Primitives/MeshBounds.h"

constexpr u32 MAX_VIEW_COUNT = 16;
constexpr u32 MAX_DIRECTIONAL_LIGHT_COUNT = 1;
constexpr u32 MAX_POINT_LIGHT_COUNT = 16;

constexpr u32 NO_ENTITY_ID = 0xFFFFFFFFu;
constexpr u32 DEFAULT_MATERIAL_INDEX = 0xFFFFFFFFu;

typealias FrustumPlanes = Array<f32x4, 6>;

struct ViewData
{
    f32x4x4 viewProjection = { };
    f32x4x4 inverseViewProjection = { };

    u32 width = 0;
    u32 height = 0;
    f32 texelWidth = 0.0f;
    f32 texelHeight = 0.0f;

    f32x3 position = { };
    FrustumPlanes frustumPlanes = { };
};

struct MeshData
{
    f32x4x4 model;

    u32 entityID;
    u32 materialIndex;

    SierraEngine::MeshBounds bounds;
};

struct MaterialData
{
    f32x3 albedoTint = { 1.0f, 1.0f, 1.0f };
    Sierra::ShaderImage2D albedoImage;
    Sierra::ShaderSampler albedoSampler;

    f32 shininess = 32.0f;
    Sierra::ShaderImage2D specularImage;
    Sierra::ShaderSampler specularSampler;

    Sierra::ShaderImage2D normalImage;
    Sierra::ShaderSampler normalSampler;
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
    Sierra::ShaderStorageBuffer materials = Sierra::NULL_STORAGE_BUFFER;

    SkyboxData skyboxData;

    Array<ViewData, MAX_VIEW_COUNT> views;

    u32 pointLightCount = 0;
    Array<PointLightData, MAX_POINT_LIGHT_COUNT> pointLights;

    u32 directionalLightCount = 0;
    Array<DirectionalLightData, MAX_DIRECTIONAL_LIGHT_COUNT> directionalLights;
};