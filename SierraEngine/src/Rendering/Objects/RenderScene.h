//
// Created by Nikolay Kanchevski on 29.11.26.
//

#pragma once

#include "../../Scene/Scene.h"
#include "../../Scene/Components/Camera.h"
#include "../../Assets/AssetManager.h"

#include "ArenaAllocator.h"
#include "ArenaBuffer.h"
#include "../Shaders/RenderScene.slang"

namespace SierraEngine
{

    class RenderScene;

    // View, which has been added to a render scene for the current frame, and which tasks draw the scene from
    struct RenderSceneView
    {
        const RenderScene& renderScene;
        u32 viewIndex = 0;
    };

    struct RenderSceneCreateInfo
    {
        const Sierra::Device& device;
        Sierra::DestructionScheduler& destructionScheduler;
        const AssetManager& assetManager;
        u32 concurrentFrameCount = 0;
    };

    class SIERRA_ENGINE_API RenderScene final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit RenderScene(const RenderSceneCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Update(const Scene& scene);

        [[nodiscard]] std::optional<RenderSceneView> AddView(const Camera& camera, const Transform& eye, Sierra::Dimensions2D dimensions);

        /* --- SETTER METHODS --- */
        void SetSkyboxImage(Sierra::ShaderImage2D image);

        /* --- GETTER METHODS --- */
        [[nodiscard]] u32 GetDrawCount() const { return drawCount; }
        [[nodiscard]] const Sierra::Buffer& GetSceneBuffer() const { return *sceneBuffers[currentFrame]; }
        [[nodiscard]] const Sierra::Buffer& GetDrawBuffer() const { return drawArenas[currentFrame].GetBuffer(); }
        [[nodiscard]] const ArenaAllocator& GetArenaAllocator() const { return assetManager->GetArenaAllocator(); }

    private:
        u32 currentFrame = 0;
        std::vector<std::unique_ptr<Sierra::Buffer>> sceneBuffers = { };

        u32 viewCount = 0;

        const AssetManager* assetManager = nullptr; // Provides geometry, materials and textures, which are shared between scenes

        u32 drawCount = 0;
        std::vector<ArenaBuffer> drawArenas = { }; // Holds a draw command for every mesh with geometry, whose first instance is the index of its mesh data
        std::vector<ArenaBuffer> meshBuffers = { };
        std::vector<ArenaBuffer> materialBuffers = { };

        Sierra::ShaderImage2D skyboxImage = Sierra::NULL_IMAGE_2D; // Equirectangular image
        std::unique_ptr<Sierra::Sampler> skyboxSampler = nullptr;

    };

}
