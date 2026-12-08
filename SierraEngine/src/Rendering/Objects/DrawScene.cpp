//
// Created by Nikolay Kanchevski on 29.11.26.
//

#include "DrawScene.h"

#include "../../Scene/Scene.h"
#include "../../Scene/Components/Camera.h"
#include "../../Scene/Components/Transform.h"
#include "../../Scene/Components/PointLight.h"
#include "../../Scene/Components/MeshRenderer.h"
#include "../../Scene/Components/WorldTransform.h"
#include "../../Scene/Components/DirectionalLight.h"

namespace SierraEngine
{

    namespace
    {
        struct alignas(16) ViewData
        {
            Matrix4x4 viewProjection = { };
            Matrix4x4 inverseViewProjection = { };

            uint32 width = 0;
            uint32 height = 0;
            float32 texelWidth = 0.0f;
            float32 texelHeight = 0.0f;

            Vector3 position = { };
        };

        struct alignas(16) MeshData
        {
            Matrix4x4 model = { };

            uint32 ID = 0;
            uint32 materialIndex = 0;
        };

        constexpr uint32 NO_MATERIAL_IMAGE_ID = std::numeric_limits<uint32>::max();

        struct alignas(16) MaterialData
        {
            ColorRGB<float32> albedoTint = { 1.0f, 1.0f, 1.0f };
            uint32 albedoImageID = NO_MATERIAL_IMAGE_ID;

            float32 shininess = 1.0f;
            uint32 specularImageID = NO_MATERIAL_IMAGE_ID;
            uint32 normalImageID = NO_MATERIAL_IMAGE_ID;
            uint32 samplerID = 0;
        };

        struct alignas(16) DirectionalLightData
        {
            Vector3 direction = { };
            float32 intensity = 1.0f;

            ColorRGB<float32> color = { };
        };

        struct alignas(16) PointLightData
        {
            Vector3 position = { };
            float32 radius = 0.0f;

            ColorRGB<float32> color = { };
            float32 intensity = 1.0f;
        };

        constexpr size MAX_VIEW_COUNT = 16;
        constexpr size MAX_MESH_COUNT = 1024;
        constexpr size MAX_MATERIAL_COUNT = 256;
        constexpr size MAX_DIRECTIONAL_LIGHT_COUNT = 4;
        constexpr size MAX_POINT_LIGHT_COUNT = 16;

        constexpr float32 MINIMUM_LIGHT_INTENSITY = 0.01f;
        constexpr float32 MINIMUM_POINT_LIGHT_RADIUS = 0.01f;

        constexpr uint16 NO_ENTITY_ID = std::numeric_limits<uint16>::max();
        constexpr uint32 NO_SKYBOX_IMAGE_ID = std::numeric_limits<uint32>::max();
        constexpr uint32 DEFAULT_MATERIAL_INDEX = 0;

        struct alignas(16) StorageBufferData
        {
            uint32 viewCount = 0;
            uint32 meshCount = 0;
            uint32 materialCount = 0;
            uint32 directionalLightCount = 0;
            uint32 pointLightCount = 0;

            uint32 skyboxImageID = NO_SKYBOX_IMAGE_ID;
            uint32 skyboxSamplerID = 0;

            std::array<ViewData, MAX_VIEW_COUNT> views = { };
            std::array<MeshData, MAX_MESH_COUNT> meshes = { };
            std::array<MaterialData, MAX_MATERIAL_COUNT> materials = { };
            std::array<DirectionalLightData, MAX_DIRECTIONAL_LIGHT_COUNT> directionalLights = { };
            std::array<PointLightData, MAX_POINT_LIGHT_COUNT> pointLights = { };
        };

        [[nodiscard]] uint32 GetMaterialImageID(const AssetManager& assetManager, const TextureID textureID) noexcept
        {
            // Textures which are not imported or uploaded yet are left out, and get picked up by a later update
            const TextureAsset* texture = assetManager.GetTexture(textureID);
            if (texture == nullptr) return NO_MATERIAL_IMAGE_ID;

            const std::optional<Sierra::SampledImageID> imageID = texture->GetImageID();
            return imageID.has_value() ? imageID->GetValue() : NO_MATERIAL_IMAGE_ID;
        }

        [[nodiscard]] MaterialData GetMaterialData(const AssetManager& assetManager, const MaterialSettings& settings, const Sierra::Sampler& sampler) noexcept
        {
            return
            {
                .albedoTint = settings.albedo.tint,
                .albedoImageID = GetMaterialImageID(assetManager, settings.albedo.texture.value_or(NO_MATERIAL_IMAGE_ID)),
                .shininess = settings.specular.shininess,
                .specularImageID = GetMaterialImageID(assetManager, settings.specular.texture.value_or(NO_MATERIAL_IMAGE_ID)),
                .normalImageID = GetMaterialImageID(assetManager, settings.normal.texture.value_or(NO_MATERIAL_IMAGE_ID)),
                .samplerID = sampler.GetID().GetValue()
            };
        }
    }

    /* --- CONSTRUCTORS --- */

    DrawScene::DrawScene(const DrawSceneCreateInfo& createInfo)
        : assetManager(&createInfo.assetManager)
    {
        APP_THROW_IF(createInfo.concurrentFrameCount == 0, Sierra::InvalidValueError("Cannot create scene resources, as specified concurrent frame count must be greater than [0]"));

        storageBuffers.resize(createInfo.concurrentFrameCount);
        for (uint32 i = 0; i < createInfo.concurrentFrameCount; i++)
        {
            storageBuffers[i] = createInfo.device.CreateBuffer({
                .name = SR_FORMAT("Storage Buffer [{0}] of Scene Resources", i),
                .memorySize = sizeof(StorageBufferData),
                .usage = Sierra::BufferUsage::Storage,
                .memoryLocation = Sierra::BufferMemoryLocation::Host
            });
        }

        // Wrap skybox around horizontally, so its seam is filtered like any other column
        skyboxSampler = createInfo.device.CreateSampler({
            .name = "Skybox Sampler of Scene Resources",
            .magFilter = Sierra::SamplerFilter::Linear,
            .minFilter = Sierra::SamplerFilter::Linear,
            .addressMode = Sierra::SamplerAddressMode::Repeat
        });

        // Repeat material textures, so meshes can tile them by going past their UV range
        materialSampler = createInfo.device.CreateSampler({
            .name = "Material Sampler of Scene Resources",
            .magFilter = Sierra::SamplerFilter::Linear,
            .minFilter = Sierra::SamplerFilter::Linear,
            .addressMode = Sierra::SamplerAddressMode::Repeat
        });
    }

    /* --- POLLING METHODS --- */

    void DrawScene::Update(const Scene& scene)
    {
        currentFrame = (currentFrame + 1) % static_cast<uint32>(storageBuffers.size());
        Sierra::Buffer& storageBuffer = *storageBuffers[currentFrame];

        StorageBufferData& storageBufferData = *storageBuffer.GetMappedMemoryAs<StorageBufferData>();
        {
            // The buffer still holds what was written to it the last time it was used, so its counts start over
            storageBufferData.viewCount = 0;
            storageBufferData.meshCount = 0;
            storageBufferData.materialCount = 0;
            storageBufferData.directionalLightCount = 0;
            storageBufferData.pointLightCount = 0;
            meshes.clear();
            materialIndices.clear();

            storageBufferData.skyboxImageID = skyboxImageID.has_value() ? skyboxImageID->GetValue() : NO_SKYBOX_IMAGE_ID;
            storageBufferData.skyboxSamplerID = skyboxSampler->GetID().GetValue();

            // Meshes without a material, or with one that is not imported, use default material
            storageBufferData.materials[DEFAULT_MATERIAL_INDEX] = GetMaterialData(*assetManager, MaterialSettings(), *materialSampler);
            storageBufferData.materialCount = DEFAULT_MATERIAL_INDEX + 1;

            const auto GetMaterialIndex = [this, &storageBufferData](const std::optional<MaterialID> materialID) -> uint32
            {
                if (!materialID.has_value()) return DEFAULT_MATERIAL_INDEX;

                // Write each material once, however many meshes use it, and remember ones which could not be written as well, so they warn only once
                const auto [iterator, inserted] = materialIndices.try_emplace(*materialID, DEFAULT_MATERIAL_INDEX);
                if (!inserted) return iterator->second;

                const MaterialAsset* material = assetManager->GetMaterial(*materialID);
                if (material == nullptr) return DEFAULT_MATERIAL_INDEX;

                if (storageBufferData.materialCount >= MAX_MATERIAL_COUNT)
                {
                    APP_WARNING("Material limit [{0}] exceeded", MAX_MATERIAL_COUNT);
                    return DEFAULT_MATERIAL_INDEX;
                }

                storageBufferData.materials[storageBufferData.materialCount] = GetMaterialData(*assetManager, material->GetSettings(), *materialSampler);
                iterator->second = storageBufferData.materialCount;

                storageBufferData.materialCount++;
                return iterator->second;
            };

            const Scene::EntityComponentCallback<const WorldTransform, const MeshRenderer> ProcessMeshes = [this, &storageBufferData, &GetMaterialIndex](const EntityID ID, const WorldTransform& worldTransform, const MeshRenderer& meshRenderer) -> bool
            {
                if (!meshRenderer.IsEnabled())
                    return false;

                // Meshes not imported yet are skipped until they are
                const MeshAsset* mesh = assetManager->GetMesh(meshRenderer.GetMesh());
                if (mesh == nullptr)
                    return false;

                if (storageBufferData.meshCount >= MAX_MESH_COUNT)
                {
                    APP_WARNING("Mesh Renderer limit [{0}] exceeded", MAX_MESH_COUNT);
                    return true;
                }

                MeshData& meshData = storageBufferData.meshes[storageBufferData.meshCount];
                meshData = {
                    .model = worldTransform.GetMatrix(),
                    .ID = ID.GetValue(),
                    .materialIndex = GetMaterialIndex(meshRenderer.GetMaterial())
                };
                meshes.push_back(mesh->GetView());

                storageBufferData.meshCount++;
                return false;
            };
            scene.ForEachEntityComponent(ProcessMeshes);

            const Scene::ComponentCallback<const WorldTransform, const DirectionalLight> ProcessDirectionalLights = [&storageBufferData](const WorldTransform& worldTransform, const DirectionalLight& directionalLight) -> bool
            {
                if (!directionalLight.IsEnabled() || directionalLight.GetIntensity() < MINIMUM_LIGHT_INTENSITY)
                    return false;

                if (storageBufferData.directionalLightCount >= MAX_DIRECTIONAL_LIGHT_COUNT)
                {
                    APP_WARNING("Directional Light limit [{0}] exceeded", MAX_DIRECTIONAL_LIGHT_COUNT);
                    return true;
                }

                DirectionalLightData& directionalLightData = storageBufferData.directionalLights[storageBufferData.directionalLightCount];
                directionalLightData = {
                    .direction = worldTransform.GetForwardDirection(),
                    .intensity = directionalLight.GetIntensity(),
                    .color = directionalLight.GetColor()
                };

                storageBufferData.directionalLightCount++;
                return false;
            };
            scene.ForEachComponent(ProcessDirectionalLights);

            const Scene::ComponentCallback<const WorldTransform, const PointLight> ProcessPointLights = [&storageBufferData](const WorldTransform& worldTransform, const PointLight& pointLight) -> bool
            {
                if (!pointLight.IsEnabled() || pointLight.GetIntensity() < MINIMUM_LIGHT_INTENSITY || pointLight.GetRadius() < MINIMUM_POINT_LIGHT_RADIUS)
                    return false;

                if (storageBufferData.pointLightCount >= MAX_POINT_LIGHT_COUNT)
                {
                    APP_WARNING("Point Light limit [{0}] exceeded", MAX_POINT_LIGHT_COUNT);
                    return true;
                }

                PointLightData& pointLightData = storageBufferData.pointLights[storageBufferData.pointLightCount];
                pointLightData = {
                    .position = worldTransform.GetPosition(),
                    .radius = pointLight.GetRadius(),
                    .color = pointLight.GetColor(),
                    .intensity = pointLight.GetIntensity()
                };

                storageBufferData.pointLightCount++;
                return false;
            };
            scene.ForEachComponent(ProcessPointLights);
        }
        storageBuffer.Flush(0, sizeof(storageBufferData));
    }

    bool DrawScene::AddView(const Camera& camera, const Transform& eye, const Sierra::Dimensions2D dimensions, uint32& outIndex)
    {
        Sierra::Buffer& storageBuffer = *storageBuffers[currentFrame];
        StorageBufferData& storageBufferData = *storageBuffer.GetMappedMemoryAs<StorageBufferData>();

        if (storageBufferData.viewCount >= MAX_VIEW_COUNT)
        {
            APP_WARNING("View limit [{0}] exceeded", MAX_VIEW_COUNT);
            return false;
        }

        ViewData& viewData = storageBufferData.views[storageBufferData.viewCount];
        viewData.viewProjection = camera.GetProjectionMatrix(static_cast<float32>(dimensions.width), static_cast<float32>(dimensions.height)) * camera.GetViewMatrix(eye);
        viewData.inverseViewProjection = glm::inverse(viewData.viewProjection);

        // Size of a pixel lets passes turn their pixel position into a clip-space one
        viewData.width = dimensions.width;
        viewData.height = dimensions.height;
        viewData.texelWidth = 1.0f / static_cast<float32>(dimensions.width);
        viewData.texelHeight = 1.0f / static_cast<float32>(dimensions.height);

        viewData.position = eye.GetPosition();

        outIndex = storageBufferData.viewCount;
        storageBufferData.viewCount++;

        storageBuffer.Flush(offsetof(StorageBufferData, viewCount), sizeof(storageBufferData.viewCount));
        storageBuffer.Flush(offsetof(StorageBufferData, views) + outIndex * sizeof(ViewData), sizeof(ViewData));

        return true;
    }

    /* --- SETTER METHODS --- */

    void DrawScene::SetSkyboxImage(const std::optional<Sierra::SampledImageID> imageID) noexcept
    {
        skyboxImageID = imageID;
    }

}
