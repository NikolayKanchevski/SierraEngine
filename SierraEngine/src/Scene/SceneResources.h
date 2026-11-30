//
// Created by Nikolay Kanchevski on 29.11.26.
//

#pragma once

#include "Components/Camera.h"
#include "../Rendering/ArenaAllocator.h"

namespace SierraEngine
{

    class Scene;
    class Transform;

    struct SceneResourcesCreateInfo
    {
        const Sierra::Device& device;
        uint32 concurrentFrameCount = 0;
    };

    struct alignas(16) ViewData
    {
        Matrix4x4 viewProjection = { };
        Matrix4x4 inverseViewProjection = { };

        Vector3 position = { };
    };

    class SIERRA_ENGINE_API SceneResources final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit SceneResources(const SceneResourcesCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        // NOTE: Must be called once per frame, before any views are added, as every frame in flight has a buffer of its own
        void Update(const Scene& scene);

        [[nodiscard]] bool AddView(const Camera& camera, const Transform& eye, Sierra::Dimensions2D dimensions, uint32& outIndex);

        /* --- GETTER METHODS --- */
        [[nodiscard]] Sierra::UniformBufferID GetUniformBufferID() const noexcept { return uniformBuffers[currentFrame]->GetUniformID(); }
        [[nodiscard]] std::span<const MeshView> GetObjectMeshes() const noexcept { return objectMeshes; }

        [[nodiscard]] ArenaAllocator& GetArenaAllocator() noexcept { return arenaAllocator; }
        [[nodiscard]] const ArenaAllocator& GetArenaAllocator() const noexcept { return arenaAllocator; }

        /* --- COPY SEMANTICS --- */
        SceneResources(const SceneResources&) = delete;
        SceneResources& operator=(const SceneResources&) = delete;

        /* --- MOVE SEMANTICS --- */
        SceneResources(SceneResources&&) noexcept = default;
        SceneResources& operator=(SceneResources&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~SceneResources() noexcept = default;

    private:
        uint32 currentFrame = 0;
        std::vector<std::unique_ptr<Sierra::Buffer>> uniformBuffers = { };

        std::vector<MeshView> objectMeshes = { };

        ArenaAllocator arenaAllocator;

    };

}
