//
// Created by Nikolay Kanchevski on 29.11.26.
//

#pragma once

#include "../../Scene/Scene.h"
#include "../../Scene/Components/Camera.h"

#include "ArenaAllocator.h"

namespace SierraEngine
{

    struct RenderSceneCreateInfo
    {
        const Sierra::Device& device;
        uint32 concurrentFrameCount = 0;
    };

    class SIERRA_ENGINE_API RenderScene final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit RenderScene(const RenderSceneCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Update(const Scene& scene);

        [[nodiscard]] bool AddView(const Camera& camera, const Transform& eye, Sierra::Dimensions2D dimensions, uint32& outIndex);

        /* --- GETTER METHODS --- */
        [[nodiscard]] Sierra::UniformBufferID GetUniformBufferID() const noexcept { return uniformBuffers[currentFrame]->GetUniformID(); }
        [[nodiscard]] std::span<const MeshView> GetMeshes() const noexcept { return meshes; }

        [[nodiscard]] ArenaAllocator& GetArenaAllocator() noexcept { return arenaAllocator; }
        [[nodiscard]] const ArenaAllocator& GetArenaAllocator() const noexcept { return arenaAllocator; }

        /* --- COPY SEMANTICS --- */
        RenderScene(const RenderScene&) = delete;
        RenderScene& operator=(const RenderScene&) = delete;

        /* --- MOVE SEMANTICS --- */
        RenderScene(RenderScene&&) noexcept = default;
        RenderScene& operator=(RenderScene&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~RenderScene() noexcept = default;

    private:
        uint32 currentFrame = 0;
        std::vector<std::unique_ptr<Sierra::Buffer>> uniformBuffers = { };

        std::vector<MeshView> meshes = { };
        ArenaAllocator arenaAllocator;

    };

    // View, which has been added to a render scene, and which tasks draw the scene from
    struct RenderSceneView
    {
        const RenderScene& renderScene;
        uint32 viewIndex = 0;
    };

}
