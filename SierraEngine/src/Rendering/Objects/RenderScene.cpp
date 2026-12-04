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

            Vector3 albedoColor = { 1.0f, 1.0f, 1.0f };
            uint32 ID = 0;

            float32 shininess = 0.0f;
            float32 specularStrength = 0.0f;
        };

        struct alignas(16) DirectionalLightData
        {
            Vector3 direction = { };
            float32 intensity = 1.0f;

            ColorRGB color = { };
        };

        struct alignas(16) PointLightData
        {
            Vector3 position = { };
            float32 radius = 0.0f;

            ColorRGB color = { };
            float32 intensity = 1.0f;
        };

        constexpr size MAX_VIEW_COUNT = 16;
        constexpr size MAX_MESH_COUNT = 1024;
        constexpr size MAX_DIRECTIONAL_LIGHT_COUNT = 4;
        constexpr size MAX_POINT_LIGHT_COUNT = 16;

        constexpr float32 MINIMUM_LIGHT_INTENSITY = 0.01f;
        constexpr float32 MINIMUM_POINT_LIGHT_RADIUS = 0.01f;

        struct alignas(16) UniformBufferData
        {
            uint32 viewCount = 0;
            uint32 meshCount = 0;
            uint32 directionalLightCount = 0;
            uint32 pointLightCount = 0;

            std::array<ViewData, MAX_VIEW_COUNT> views = { };
            std::array<MeshData, MAX_MESH_COUNT> meshes = { };
            std::array<DirectionalLightData, MAX_DIRECTIONAL_LIGHT_COUNT> directionalLights = { };
            std::array<PointLightData, MAX_POINT_LIGHT_COUNT> pointLights = { };
        };
    }

    /* --- CONSTRUCTORS --- */

    RenderScene::RenderScene(const RenderSceneCreateInfo& createInfo)
        : arenaAllocator({ .device = createInfo.device })
    {
        APP_THROW_IF(createInfo.concurrentFrameCount == 0, Sierra::InvalidValueError("Cannot create scene resources, as specified concurrent frame count must be greater than [0]"));

        uniformBuffers.resize(createInfo.concurrentFrameCount);
        for (uint32 i = 0; i < createInfo.concurrentFrameCount; i++)
        {
            uniformBuffers[i] = createInfo.device.CreateBuffer({
                .name = SR_FORMAT("Uniform Buffer [{0}] of Scene Resources", i),
                .memorySize = sizeof(UniformBufferData),
                .usage = Sierra::BufferUsage::Uniform,
                .memoryLocation = Sierra::BufferMemoryLocation::RAM
            });
        }
    }

    /* --- POLLING METHODS --- */

    void RenderScene::Update(const Scene& scene)
    {
        currentFrame = (currentFrame + 1) % static_cast<uint32>(uniformBuffers.size());
        Sierra::Buffer& uniformBuffer = *uniformBuffers[currentFrame];

        UniformBufferData& uniformBufferData = *uniformBuffer.GetMappedMemoryAs<UniformBufferData>();
        {
            // The buffer still holds what was written to it the last time it was used, so its counts start over
            uniformBufferData.viewCount = 0;
            uniformBufferData.meshCount = 0;
            uniformBufferData.directionalLightCount = 0;
            uniformBufferData.pointLightCount = 0;
            meshes.clear();

            const Scene::EntityComponentCallback<const WorldTransform, const MeshRenderer> ProcessMeshes = [this, &uniformBufferData](const EntityID ID, const WorldTransform& worldTransform, const MeshRenderer& meshRenderer) -> bool
            {
                if (!meshRenderer.IsEnabled())
                    return false;

                if (uniformBufferData.meshCount >= MAX_MESH_COUNT)
                {
                    APP_WARNING("Mesh Renderer limit [{0}] exceeded", MAX_MESH_COUNT);
                    return true;
                }

                MeshData& meshData = uniformBufferData.meshes[uniformBufferData.meshCount];
                meshData = {
                    .model = worldTransform.GetMatrix(),
                    .albedoColor = meshRenderer.GetAlbedoColor(),
                    .ID = ID.GetValue(),
                    .shininess = meshRenderer.GetShininess(),
                    .specularStrength = meshRenderer.GetSpecularStrength()
                };
                meshes.push_back(meshRenderer.GetMesh());

                uniformBufferData.meshCount++;
                return false;
            };
            scene.ForEachEntityComponent(ProcessMeshes);

            const Scene::ComponentCallback<const WorldTransform, const DirectionalLight> ProcessDirectionalLights = [&uniformBufferData](const WorldTransform& worldTransform, const DirectionalLight& directionalLight) -> bool
            {
                if (!directionalLight.IsEnabled() || directionalLight.GetIntensity() < MINIMUM_LIGHT_INTENSITY)
                    return false;

                if (uniformBufferData.directionalLightCount >= MAX_DIRECTIONAL_LIGHT_COUNT)
                {
                    APP_WARNING("Directional Light limit [{0}] exceeded", MAX_DIRECTIONAL_LIGHT_COUNT);
                    return true;
                }

                DirectionalLightData& directionalLightData = uniformBufferData.directionalLights[uniformBufferData.directionalLightCount];
                directionalLightData = {
                    .direction = worldTransform.GetForwardDirection(),
                    .intensity = directionalLight.GetIntensity(),
                    .color = directionalLight.GetColor()
                };

                uniformBufferData.directionalLightCount++;
                return false;
            };
            scene.ForEachComponent(ProcessDirectionalLights);

            const Scene::ComponentCallback<const WorldTransform, const PointLight> ProcessPointLights = [&uniformBufferData](const WorldTransform& worldTransform, const PointLight& pointLight) -> bool
            {
                if (!pointLight.IsEnabled() || pointLight.GetIntensity() < MINIMUM_LIGHT_INTENSITY || pointLight.GetRadius() < MINIMUM_POINT_LIGHT_RADIUS)
                    return false;

                if (uniformBufferData.pointLightCount >= MAX_POINT_LIGHT_COUNT)
                {
                    APP_WARNING("Point Light limit [{0}] exceeded", MAX_POINT_LIGHT_COUNT);
                    return true;
                }

                PointLightData& pointLightData = uniformBufferData.pointLights[uniformBufferData.pointLightCount];
                pointLightData = {
                    .position = worldTransform.GetPosition(),
                    .radius = pointLight.GetRadius(),
                    .color = pointLight.GetColor(),
                    .intensity = pointLight.GetIntensity()
                };

                uniformBufferData.pointLightCount++;
                return false;
            };
            scene.ForEachComponent(ProcessPointLights);
        }
        uniformBuffer.Flush(0, sizeof(uniformBufferData));
    }

    bool RenderScene::AddView(const Camera& camera, const Transform& eye, const Sierra::Dimensions2D dimensions, uint32& outIndex)
    {
        Sierra::Buffer& uniformBuffer = *uniformBuffers[currentFrame];
        UniformBufferData& uniformBufferData = *uniformBuffer.GetMappedMemoryAs<UniformBufferData>();

        if (uniformBufferData.viewCount >= MAX_VIEW_COUNT)
        {
            APP_WARNING("View limit [{0}] exceeded", MAX_VIEW_COUNT);
            return false;
        }

        ViewData& viewData = uniformBufferData.views[uniformBufferData.viewCount];
        viewData.viewProjection = camera.GetProjectionMatrix(static_cast<float32>(dimensions.width), static_cast<float32>(dimensions.height)) * camera.GetViewMatrix(eye);
        viewData.inverseViewProjection = glm::inverse(viewData.viewProjection);

        // Size of a pixel lets passes turn their pixel position into a clip-space one
        viewData.width = dimensions.width;
        viewData.height = dimensions.height;
        viewData.texelWidth = 1.0f / static_cast<float32>(dimensions.width);
        viewData.texelHeight = 1.0f / static_cast<float32>(dimensions.height);

        viewData.position = eye.GetPosition();

        outIndex = uniformBufferData.viewCount;
        uniformBufferData.viewCount++;

        uniformBuffer.Flush(offsetof(UniformBufferData, viewCount), sizeof(uniformBufferData.viewCount));
        uniformBuffer.Flush(offsetof(UniformBufferData, views) + outIndex * sizeof(ViewData), sizeof(ViewData));

        return true;
    }


}
