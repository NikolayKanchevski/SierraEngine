//
// Created by Nikolay Kanchevski on 29.11.26.
//
#include "SceneResources.h"

#include "Scene.h"
#include "Components/Camera.h"
#include "Components/Transform.h"
#include "Components/PointLight.h"
#include "Components/MeshRenderer.h"
#include "Components/WorldTransform.h"
#include "Components/DirectionalLight.h"

namespace SierraEngine
{

    namespace
    {
        struct alignas(16) ObjectData
        {
            Matrix4x4 model = { };

            Vector3 albedoColor = { 1.0f, 1.0f, 1.0f };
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

        constexpr size MAX_OBJECT_COUNT = 1024;
        constexpr size MAX_VIEW_COUNT = 16;
        constexpr size MAX_DIRECTIONAL_LIGHT_COUNT = 4;
        constexpr size MAX_POINT_LIGHT_COUNT = 16;

        constexpr float32 MINIMUM_LIGHT_INTENSITY = 0.01f;
        constexpr float32 MINIMUM_POINT_LIGHT_RADIUS = 0.01f;

        struct alignas(16) UniformBufferData
        {
            uint32 objectCount = 0;
            uint32 viewCount = 0;
            uint32 directionalLightCount = 0;
            uint32 pointLightCount = 0;

            std::array<ObjectData, MAX_OBJECT_COUNT> objects = { };
            std::array<ViewData, MAX_VIEW_COUNT> views = { };
            std::array<DirectionalLightData, MAX_DIRECTIONAL_LIGHT_COUNT> directionalLights = { };
            std::array<PointLightData, MAX_POINT_LIGHT_COUNT> pointLights = { };
        };
    }

    /* --- CONSTRUCTORS --- */

    SceneResources::SceneResources(const SceneResourcesCreateInfo& createInfo)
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

    void SceneResources::Update(const Scene& scene)
    {
        currentFrame = (currentFrame + 1) % static_cast<uint32>(uniformBuffers.size());
        Sierra::Buffer& uniformBuffer = *uniformBuffers[currentFrame];

        UniformBufferData& uniformBufferData = *uniformBuffer.GetMappedMemoryAs<UniformBufferData>();
        {
            // The buffer still holds what was written to it the last time it was used, so its counts start over
            uniformBufferData.objectCount = 0;
            uniformBufferData.viewCount = 0;
            uniformBufferData.directionalLightCount = 0;
            uniformBufferData.pointLightCount = 0;
            objectMeshes.clear();

            const Scene::ComponentCallback<const WorldTransform, const MeshRenderer> ProcessMeshes = [this, &uniformBufferData](const WorldTransform& worldTransform, const MeshRenderer& meshRenderer) -> bool
            {
                if (!meshRenderer.IsEnabled())
                    return false;

                if (uniformBufferData.objectCount >= MAX_OBJECT_COUNT)
                {
                    APP_WARNING("Mesh Renderer limit [{0}] exceeded", MAX_OBJECT_COUNT);
                    return true;
                }

                ObjectData& objectData = uniformBufferData.objects[uniformBufferData.objectCount];
                objectData = {
                    .model = worldTransform.GetMatrix(),
                    .albedoColor = meshRenderer.GetAlbedoColor(),
                    .shininess = meshRenderer.GetShininess(),
                    .specularStrength = meshRenderer.GetSpecularStrength()
                };
                objectMeshes.push_back(meshRenderer.GetMesh());

                uniformBufferData.objectCount++;
                return false;
            };
            scene.ForEachComponent(ProcessMeshes);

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

    bool SceneResources::AddView(const Camera& camera, const Transform& eye, const Sierra::Dimensions2D dimensions, uint32& outIndex)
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
        viewData.position = eye.GetPosition();

        outIndex = uniformBufferData.viewCount;
        uniformBufferData.viewCount++;

        uniformBuffer.Flush(offsetof(UniformBufferData, viewCount), sizeof(uniformBufferData.viewCount));
        uniformBuffer.Flush(offsetof(UniformBufferData, views) + outIndex * sizeof(ViewData), sizeof(ViewData));

        return true;
    }


}
