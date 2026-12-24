//
// Created by Nikolay Kanchevski on 29.11.26.
//

#pragma once

#include "../../Scene/Scene.h"
#include "../../Scene/Components/Camera.h"
#include "../../Assets/AssetManager.h"

#include "ArenaAllocator.h"
#include "ArenaBuffer.h"

namespace SierraEngine
{

    struct DrawSceneCreateInfo
    {
        const Sierra::Device& device;
        Sierra::DestructionScheduler& destructionScheduler;
        const AssetManager& assetManager;
        u32 concurrentFrameCount = 0;
    };

    class SIERRA_ENGINE_API DrawScene final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit DrawScene(const DrawSceneCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Update(const Scene& scene);

        [[nodiscard]] std::optional<u32> AddView(const Camera& camera, const Transform& eye, Sierra::Dimensions2D dimensions);

        /* --- SETTER METHODS --- */
        void SetSkyboxImage(std::optional<Sierra::SampledImageID> imageID);

        /* --- GETTER METHODS --- */
        [[nodiscard]] Sierra::StorageBufferID GetStorageBufferID() const { return *sceneBuffers[currentFrame]->GetStorageID(); }
        [[nodiscard]] std::span<const MeshView> GetMeshes() const { return meshes; }

        [[nodiscard]] const ArenaAllocator& GetArenaAllocator() const { return assetManager->GetArenaAllocator(); }

    private:
        u32 currentFrame = 0;
        std::vector<std::unique_ptr<Sierra::Buffer>> sceneBuffers = { };

        const AssetManager* assetManager = nullptr; // Provides geometry, materials and textures, which are shared between scenes

        std::vector<MeshView> meshes = { };
        std::unique_ptr<Sierra::Sampler> materialSampler = nullptr;

        std::vector<ArenaBuffer> meshBuffers = { };
        std::vector<ArenaBuffer> materialBuffers = { };

        std::optional<Sierra::SampledImageID> skyboxImageID = std::nullopt; // Equirectangular image
        std::unique_ptr<Sierra::Sampler> skyboxSampler = nullptr;

    };

    // View, which has been added to a draw scene, and which tasks draw the scene from
    struct DrawSceneView
    {
        const DrawScene& drawScene;
        u32 viewIndex = 0;
    };

}
