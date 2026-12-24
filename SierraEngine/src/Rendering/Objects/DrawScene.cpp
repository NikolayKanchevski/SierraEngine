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

#include "../Shaders/DrawScene.slang"

namespace SierraEngine
{

    namespace
    {
        constexpr f32 MINIMUM_LIGHT_INTENSITY = 0.01f;
        constexpr f32 MINIMUM_POINT_LIGHT_RADIUS = 0.01f;

        constexpr u32 INITIAL_MESH_CAPACITY = 256;
        constexpr u32 INITIAL_MATERIAL_CAPACITY = 64;

        [[nodiscard]] Sierra::ShaderImage2D GetMaterialImage(const AssetManager& assetManager, const std::optional<TextureID> textureID)
        {
            // Textures which are not imported or uploaded yet are left out, and get picked up by a later update
            if (!textureID.has_value()) return Sierra::NULL_IMAGE_2D;
            const TextureAsset* texture = assetManager.GetTexture(*textureID);
            if (texture == nullptr) return Sierra::NULL_IMAGE_2D;

            return texture->GetImageID().value_or(Sierra::NULL_IMAGE_2D);
        }

        [[nodiscard]] MaterialData GetMaterialData(const AssetManager& assetManager, const MaterialSettings& settings, const Sierra::Sampler& sampler)
        {
            return
            {
                .albedoTint = settings.albedo.tint,
                .albedoImage = GetMaterialImage(assetManager, settings.albedo.texture),
                .shininess = settings.specular.shininess,
                .specularImage = GetMaterialImage(assetManager, settings.specular.texture),
                .normalImage = GetMaterialImage(assetManager, settings.normal.texture),
                .sampler = sampler.GetID()
            };
        }
    }

    /* --- CONSTRUCTORS --- */

    DrawScene::DrawScene(const DrawSceneCreateInfo& createInfo)
        : assetManager(&createInfo.assetManager)
    {
        APP_THROW_IF(createInfo.concurrentFrameCount == 0, Sierra::InvalidValueError("Cannot create scene resources, as specified concurrent frame count must be greater than [0]"));

        sceneBuffers.resize(createInfo.concurrentFrameCount);
        meshBuffers.reserve(createInfo.concurrentFrameCount);
        materialBuffers.reserve(createInfo.concurrentFrameCount);
        for (u32 i = 0; i < createInfo.concurrentFrameCount; i++)
        {
            APP_THROW_IF(createInfo.device.CreateBuffer({
                .name = SR_FORMAT("Storage Buffer [{0}] of Scene Resources", i),
                .memorySize = sizeof(SceneData),
                .usage = Sierra::BufferUsage::Storage,
                .memoryLocation = Sierra::BufferMemoryLocation::Host
            }, sceneBuffers[i]) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError(SR_FORMAT("Could not create storage buffer [{0}] of scene resources", i)));

            const std::string meshBufferName = SR_FORMAT("Mesh Buffer [{0}] of Scene Resources", i);
            meshBuffers.emplace_back(ArenaBufferCreateInfo {
                .name = meshBufferName,
                .initialMemorySize = INITIAL_MESH_CAPACITY * sizeof(MeshData),
                .usage = Sierra::BufferUsage::Storage,
                .device = createInfo.device,
                .destructionScheduler = createInfo.destructionScheduler
            });

            const std::string materialBufferName = SR_FORMAT("Material Buffer [{0}] of Scene Resources", i);
            materialBuffers.emplace_back(ArenaBufferCreateInfo {
                .name = materialBufferName,
                .initialMemorySize = INITIAL_MATERIAL_CAPACITY * sizeof(MaterialData),
                .usage = Sierra::BufferUsage::Storage,
                .device = createInfo.device,
                .destructionScheduler = createInfo.destructionScheduler
            });
        }

        // Wrap skybox around horizontally, so its seam is filtered like any other column
        APP_THROW_IF(createInfo.device.CreateSampler({
            .name = "Skybox Sampler of Scene Resources",
            .magFilter = Sierra::SamplerFilter::Linear,
            .minFilter = Sierra::SamplerFilter::Linear,
            .addressMode = Sierra::SamplerAddressMode::Repeat
        }, skyboxSampler) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError("Could not create sampler [Skybox Sampler of Scene Resources]"));

        // Repeat material textures, so meshes can tile them by going past their UV range
        APP_THROW_IF(createInfo.device.CreateSampler({
            .name = "Material Sampler of Scene Resources",
            .magFilter = Sierra::SamplerFilter::Linear,
            .minFilter = Sierra::SamplerFilter::Linear,
            .addressMode = Sierra::SamplerAddressMode::Repeat
        }, materialSampler) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError("Could not create sampler [Material Sampler of Scene Resources]"));
    }

    /* --- POLLING METHODS --- */

    void DrawScene::Update(const Scene& scene)
    {
        currentFrame = (currentFrame + 1) % static_cast<u32>(sceneBuffers.size());

        ArenaBuffer& meshBuffer = meshBuffers[currentFrame];
        meshBuffer.Reset();

        ArenaBuffer& materialBuffer = materialBuffers[currentFrame];
        materialBuffer.Reset();

        Sierra::Buffer& sceneBuffer = *sceneBuffers[currentFrame];
        {
            SceneData& sceneData = *sceneBuffer.GetMappedMemoryAs<SceneData>();

            // Meshes without a material, or with one that is not imported, use default material
            sceneData.defaultMaterial = GetMaterialData(*assetManager, MaterialSettings(), *materialSampler);

            sceneData.skyboxData.image = skyboxImageID.value_or(Sierra::NULL_IMAGE_2D);
            sceneData.skyboxData.sampler = skyboxSampler->GetID();

            // The buffer still holds what was written to it the last time it was used, so its counts start over
            sceneData.viewCount = 0;
            sceneData.directionalLightCount = 0;
            sceneData.pointLightCount = 0;
            meshes.clear();

            std::unordered_map<MaterialID, u32> materialIndices = { };
            const auto GetMaterialIndex = [this, &materialBuffer, &materialIndices](const std::optional<MaterialID> materialID) -> u32
            {
                if (!materialID.has_value()) return DEFAULT_MATERIAL_INDEX;

                // Write each material once, however many meshes use it, and remember ones which are not imported as well, so they are looked up only once
                const auto [iterator, inserted] = materialIndices.try_emplace(*materialID, DEFAULT_MATERIAL_INDEX);
                if (!inserted) return iterator->second;

                const MaterialAsset* material = assetManager->GetMaterial(*materialID);
                if (material == nullptr) return DEFAULT_MATERIAL_INDEX;

                iterator->second = materialBuffer.WriteAs(GetMaterialData(*assetManager, material->GetSettings(), *materialSampler));
                return iterator->second;
            };

            const Scene::EntityComponentCallback<const WorldTransform, const MeshRenderer> ProcessMeshes = [this, &meshBuffer, &GetMaterialIndex](const EntityID ID, const WorldTransform& worldTransform, const MeshRenderer& meshRenderer) -> bool
            {
                if (!meshRenderer.enabled)
                    return false;

                // Meshes not imported yet are skipped until they are
                const MeshAsset* mesh = assetManager->GetMesh(meshRenderer.mesh);
                if (mesh == nullptr)
                    return false;

                const MeshData meshData
                {
                    .model = worldTransform.matrix,
                    .ID = ID.GetValue(),
                    .materialIndex = GetMaterialIndex(meshRenderer.material)
                };
                meshBuffer.WriteAs(meshData);
                meshes.push_back(mesh->GetView());
                return false;
            };
            scene.ForEachEntityComponent(ProcessMeshes);

            // Buffers may have been replaced while growing, so their IDs are only final once everything is written
            sceneData.meshes = meshBuffer.GetStorageID();
            sceneData.materials = materialBuffer.GetStorageID();

            const Scene::ComponentCallback<const WorldTransform, const DirectionalLight> ProcessDirectionalLights = [&sceneData](const WorldTransform& worldTransform, const DirectionalLight& directionalLight) -> bool
            {
                if (!directionalLight.enabled || directionalLight.intensity < MINIMUM_LIGHT_INTENSITY)
                    return false;

                if (sceneData.directionalLightCount >= MAX_DIRECTIONAL_LIGHT_COUNT)
                {
                    APP_WARNING("Directional Light limit [{0}] exceeded", MAX_DIRECTIONAL_LIGHT_COUNT);
                    return true;
                }

                DirectionalLightData& directionalLightData = sceneData.directionalLights[sceneData.directionalLightCount];
                directionalLightData = {
                    .direction = worldTransform.GetForwardDirection(),
                    .intensity = directionalLight.intensity,
                    .color = directionalLight.color
                };

                sceneData.directionalLightCount++;
                return false;
            };
            scene.ForEachComponent(ProcessDirectionalLights);

            const Scene::ComponentCallback<const WorldTransform, const PointLight> ProcessPointLights = [&sceneData](const WorldTransform& worldTransform, const PointLight& pointLight) -> bool
            {
                if (!pointLight.enabled || pointLight.intensity < MINIMUM_LIGHT_INTENSITY || pointLight.radius < MINIMUM_POINT_LIGHT_RADIUS)
                    return false;

                if (sceneData.pointLightCount >= MAX_POINT_LIGHT_COUNT)
                {
                    APP_WARNING("Point Light limit [{0}] exceeded", MAX_POINT_LIGHT_COUNT);
                    return true;
                }

                PointLightData& pointLightData = sceneData.pointLights[sceneData.pointLightCount];
                pointLightData = {
                    .position = worldTransform.GetPosition(),
                    .radius = pointLight.radius,
                    .color = pointLight.color,
                    .intensity = pointLight.intensity
                };

                sceneData.pointLightCount++;
                return false;
            };
            scene.ForEachComponent(ProcessPointLights);
        }
        sceneBuffer.Flush(0, sizeof(SceneData));
    }

    std::optional<u32> DrawScene::AddView(const Camera& camera, const Transform& eye, const Sierra::Dimensions2D dimensions)
    {
        Sierra::Buffer& sceneBuffer = *sceneBuffers[currentFrame];
        SceneData& sceneData = *sceneBuffer.GetMappedMemoryAs<SceneData>();

        if (sceneData.viewCount >= MAX_VIEW_COUNT)
        {
            APP_WARNING("View limit [{0}] exceeded", MAX_VIEW_COUNT);
            return std::nullopt;
        }

        ViewData& viewData = sceneData.views[sceneData.viewCount];
        viewData.viewProjection = camera.GetProjectionMatrix(static_cast<f32>(dimensions.width), static_cast<f32>(dimensions.height)) * camera.GetViewMatrix(eye);
        viewData.inverseViewProjection = glm::inverse(viewData.viewProjection);

        // Size of a pixel lets passes turn their pixel position into a clip-space one
        viewData.width = dimensions.width;
        viewData.height = dimensions.height;
        viewData.texelWidth = 1.0f / static_cast<f32>(dimensions.width);
        viewData.texelHeight = 1.0f / static_cast<f32>(dimensions.height);

        viewData.position = eye.position;

        const u32 index = sceneData.viewCount;
        sceneData.viewCount++;

        sceneBuffer.Flush(offsetof(SceneData, viewCount), sizeof(sceneData.viewCount));
        sceneBuffer.Flush(offsetof(SceneData, views) + index * sizeof(ViewData), sizeof(ViewData));

        return index;
    }

    /* --- SETTER METHODS --- */

    void DrawScene::SetSkyboxImage(const std::optional<Sierra::SampledImageID> imageID)
    {
        skyboxImageID = imageID;
    }

}
