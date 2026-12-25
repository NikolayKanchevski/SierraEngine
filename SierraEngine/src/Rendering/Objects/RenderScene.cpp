//
// Created by Nikolay Kanchevski on 29.11.26.
//

#include "RenderScene.h"

#include "../../Scene/Scene.h"
#include "../../Scene/Components/Camera.h"
#include "../../Scene/Components/Transform.h"
#include "../../Scene/Components/PointLight.h"
#include "../../Scene/Components/MeshRenderer.h"
#include "../../Scene/Components/WorldTransform.h"
#include "../../Scene/Components/DirectionalLight.h"
#include "../../Scene/Components/ShapeRenderer.h"

#include <Sierra/src/Rendering/Shaders/DrawIndirect.slang>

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
            if (!textureID.has_value()) return Sierra::NULL_IMAGE_2D;

            const TextureAsset* texture = assetManager.GetTexture(*textureID);
            if (texture == nullptr) return Sierra::NULL_IMAGE_2D;

            return texture->GetImage();
        }

        [[nodiscard]] Sierra::ShaderSampler GetSampler(const AssetManager& assetManager, const std::optional<TextureID> textureID)
        {
            if (!textureID.has_value()) return Sierra::NULL_SAMPLER;
            return assetManager.GetSampler(*textureID);
        }

        [[nodiscard]] MaterialData GetMaterialData(const AssetManager& assetManager, const MaterialSettings& settings)
        {
            return
            {
                .albedoTint = settings.albedo.tint,
                .albedoImage = GetMaterialImage(assetManager, settings.albedo.texture),
                .albedoSampler = GetSampler(assetManager, settings.albedo.texture),
                .shininess = settings.specular.shininess,
                .specularImage = GetMaterialImage(assetManager, settings.specular.texture),
                .specularSampler = GetSampler(assetManager, settings.specular.texture),
                .normalImage = GetMaterialImage(assetManager, settings.normal.texture),
                .normalSampler = GetSampler(assetManager, settings.normal.texture),
            };
        }

        [[nodiscard]] FrustumPlanes GetFrustumPlanes(const f32x4x4& viewProjection)
        {
            const f32x4x4 matrix = glm::transpose(viewProjection); // Rows of the view-projection matrix

            FrustumPlanes frustumPlanes = { };

            frustumPlanes[0] = matrix[3] + matrix[0];
            frustumPlanes[0] /= glm::length(f32x3(frustumPlanes[0]));

            frustumPlanes[1] = matrix[3] - matrix[0];
            frustumPlanes[1] /= glm::length(f32x3(frustumPlanes[1]));

            frustumPlanes[2] = matrix[3] + matrix[1];
            frustumPlanes[2] /= glm::length(f32x3(frustumPlanes[2]));

            frustumPlanes[3] = matrix[3] - matrix[1];
            frustumPlanes[3] /= glm::length(f32x3(frustumPlanes[3]));

            frustumPlanes[4] = matrix[2];
            frustumPlanes[4] /= glm::length(f32x3(frustumPlanes[4]));

            frustumPlanes[5] = matrix[3] - matrix[2];
            frustumPlanes[5] /= glm::length(f32x3(frustumPlanes[5]));

            return frustumPlanes;
        }
    }

    /* --- CONSTRUCTORS --- */

    RenderScene::RenderScene(const RenderSceneCreateInfo& createInfo)
        : assetManager(&createInfo.assetManager)
    {
        APP_THROW_IF(createInfo.concurrentFrameCount == 0, Sierra::InvalidValueError("Cannot create scene resources, as specified concurrent frame count must be greater than [0]"));

        sceneBuffers.resize(createInfo.concurrentFrameCount);
        drawArenas.reserve(createInfo.concurrentFrameCount);
        meshBuffers.reserve(createInfo.concurrentFrameCount);
        materialBuffers.reserve(createInfo.concurrentFrameCount);

        for (u32 i = 0; i < createInfo.concurrentFrameCount; i++)
        {
            APP_THROW_IF(createInfo.device.CreateBuffer({
                .name = SR_FORMAT("Scene Buffer [{0}] of Render Scene", i),
                .memorySize = sizeof(SceneData),
                .usage = Sierra::BufferUsage::Uniform,
                .memoryLocation = Sierra::BufferMemoryLocation::Host
            }, sceneBuffers[i]) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError(SR_FORMAT("Could not create scene buffer [{0}] of Render Scene", i)));

            drawArenas.emplace_back(ArenaBufferCreateInfo {
                .name = SR_FORMAT("Draw Buffer [{0}] of Render Scene", i),
                .initialMemorySize = INITIAL_MESH_CAPACITY * sizeof(Sierra::DrawIndexedIndirectCommandData),
                .usage = Sierra::BufferUsage::Storage | Sierra::BufferUsage::Indirect,
                .device = createInfo.device,
                .destructionScheduler = createInfo.destructionScheduler
            });
            
            meshBuffers.emplace_back(ArenaBufferCreateInfo {
                .name = SR_FORMAT("Mesh Buffer [{0}] of Render Scene", i),
                .initialMemorySize = INITIAL_MESH_CAPACITY * sizeof(MeshData),
                .usage = Sierra::BufferUsage::Storage,
                .device = createInfo.device,
                .destructionScheduler = createInfo.destructionScheduler
            });

            materialBuffers.emplace_back(ArenaBufferCreateInfo {
                .name = SR_FORMAT("Material Buffer [{0}] of Render Scene", i),
                .initialMemorySize = INITIAL_MATERIAL_CAPACITY * sizeof(MaterialData),
                .usage = Sierra::BufferUsage::Storage,
                .device = createInfo.device,
                .destructionScheduler = createInfo.destructionScheduler
            });
        }

        // Wrap skybox around horizontally, so its seam is filtered like any other column
        APP_THROW_IF(createInfo.device.CreateSampler({
            .name = "Skybox Sampler of Render Scene",
            .magFilter = Sierra::SamplerFilter::Linear,
            .minFilter = Sierra::SamplerFilter::Linear,
            .addressMode = Sierra::SamplerAddressMode::Repeat
        }, skyboxSampler) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError("Could not create sampler [Skybox Sampler of Render Scene]"));
    }

    /* --- POLLING METHODS --- */

    void RenderScene::Update(const Scene& scene)
    {
        currentFrame = (currentFrame + 1) % static_cast<u32>(sceneBuffers.size());
        viewCount = 0;

        ArenaBuffer& drawArena = drawArenas[currentFrame];
        drawArena.Reset();

        ArenaBuffer& meshArena = meshBuffers[currentFrame];
        meshArena.Reset();

        ArenaBuffer& materialArena = materialBuffers[currentFrame];
        materialArena.Reset();

        Sierra::Buffer& sceneBuffer = *sceneBuffers[currentFrame];
        {
            SceneData& sceneData = *sceneBuffer.GetMappedMemoryAs<SceneData>();
            sceneData.skyboxData.image = skyboxImage;
            sceneData.skyboxData.sampler = *skyboxSampler;

            // The buffer still holds what was written to it the last time it was used, so its counts start over (views persist, and are rewritten by whoever updates them)
            sceneData.directionalLightCount = 0;
            sceneData.pointLightCount = 0;
            drawCount = 0;

            std::unordered_map<MaterialID, u32> materialIndices = { };
            const auto GetMaterialIndex = [this, &materialArena, &materialIndices](const std::optional<MaterialID> materialID) -> u32
            {
                if (!materialID.has_value()) return DEFAULT_MATERIAL_INDEX;

                // Write each material once, however many meshes use it, and remember ones which are not imported as well, so they are looked up only once
                const auto [iterator, inserted] = materialIndices.try_emplace(*materialID, DEFAULT_MATERIAL_INDEX);
                if (!inserted) return iterator->second;

                const MaterialAsset* material = assetManager->GetMaterial(*materialID);
                if (material == nullptr) return DEFAULT_MATERIAL_INDEX;

                iterator->second = materialArena.WriteAs(GetMaterialData(*assetManager, material->GetSettings()));
                return iterator->second;
            };

            const auto WriteMesh = [this, &drawArena, &meshArena, &GetMaterialIndex](const EntityID entityID, const WorldTransform& worldTransform, const MeshView& view, const MeshBounds& bounds, const std::optional<MaterialID> material) -> void
            {
                const MeshData meshData
                {
                    .model = worldTransform.matrix,
                    .entityID = std::to_underlying(entityID),
                    .materialIndex = GetMaterialIndex(material),
                    .bounds = bounds
                };

                const u32 meshIndex = meshArena.WriteAs(meshData);

                // Meshes without geometry get no draw, which does not shift the rest, as each draw carries the index of its own mesh
                if (view.indexCount == 0)
                    return;

                const Sierra::DrawIndexedIndirectCommandData drawCommand
                {
                    .indexCount = view.indexCount,
                    .instanceCount = 1,
                    .firstIndex = view.indexOffset,
                    .vertexOffset = static_cast<i32>(view.vertexOffset),
                    .firstInstance = meshIndex
                };
                drawArena.WriteAs(drawCommand);
                drawCount++;
            };

            const Scene::EntityComponentCallback<const WorldTransform, const MeshRenderer> ProcessMeshes = [this, &WriteMesh](const EntityID entityID, const WorldTransform& worldTransform, const MeshRenderer& meshRenderer) -> bool
            {
                if (!meshRenderer.enabled)
                    return false;

                // Meshes not imported yet are skipped until they are
                const MeshAsset* mesh = assetManager->GetMesh(meshRenderer.mesh);
                if (mesh != nullptr) WriteMesh(entityID, worldTransform, mesh->GetMesh(), mesh->GetBounds(), meshRenderer.material);

                return false;
            };
            scene.ForEachEntityComponent(ProcessMeshes);

            const Scene::EntityComponentCallback<const WorldTransform, const ShapeRenderer> ProcessShapes = [&WriteMesh](const EntityID entityID, const WorldTransform& worldTransform, const ShapeRenderer& shapeRenderer) -> bool
            {
                if (!shapeRenderer.enabled)
                    return false;

                WriteMesh(entityID, worldTransform, shapeRenderer.GetMesh(), shapeRenderer.GetBounds(), shapeRenderer.material);
                return false;
            };
            scene.ForEachEntityComponent(ProcessShapes);

            // Buffers may have been replaced while growing, so their IDs are only final once everything is written
            sceneData.meshes = meshArena.GetBuffer();
            sceneData.materials = materialArena.GetBuffer();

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

    std::optional<RenderSceneView> RenderScene::AddView(const Camera& camera, const Transform& eye, const Sierra::Dimensions2D dimensions)
    {
        if (viewCount >= MAX_VIEW_COUNT)
        {
            APP_WARNING("Cannot add view to render scene, as it already holds the maximum of [{0}] views this frame", MAX_VIEW_COUNT);
            return std::nullopt;
        }
        const u32 viewIndex = viewCount++;

        // Every frame has a scene buffer of its own, so views are written to that of the current one, after it has been updated
        Sierra::Buffer& sceneBuffer = *sceneBuffers[currentFrame];
        SceneData& sceneData = *sceneBuffer.GetMappedMemoryAs<SceneData>();

        ViewData& viewData = sceneData.views[viewIndex];
        viewData.viewProjection = camera.GetProjectionMatrix(static_cast<f32>(dimensions.width), static_cast<f32>(dimensions.height)) * camera.GetViewMatrix(eye);
        viewData.inverseViewProjection = glm::inverse(viewData.viewProjection);

        // Size of a pixel lets passes turn their pixel position into a clip-space one
        viewData.width = dimensions.width;
        viewData.height = dimensions.height;
        viewData.texelWidth = 1.0f / static_cast<f32>(dimensions.width);
        viewData.texelHeight = 1.0f / static_cast<f32>(dimensions.height);

        viewData.position = eye.position;
        viewData.frustumPlanes = GetFrustumPlanes(viewData.viewProjection);

        sceneBuffer.Flush(offsetof(SceneData, views) + viewIndex * sizeof(ViewData), sizeof(ViewData));
        return RenderSceneView { .renderScene = *this, .viewIndex = viewIndex };
    }

    /* --- SETTER METHODS --- */

    void RenderScene::SetSkyboxImage(const Sierra::ShaderImage2D image)
    {
        skyboxImage = image;
    }

}
