//
// Created by Nikolay Kanchevski on 29.11.26.
//

#pragma once

#include "../../Scene/Scene.h"
#include "../../Scene/Components/Camera.h"
#include "../../Assets/AssetManager.h"

#include "ArenaAllocator.h"

namespace SierraEngine
{

    struct DrawSceneCreateInfo
    {
        const Sierra::Device& device;
        const AssetManager& assetManager;
        uint32 concurrentFrameCount = 0;
    };

    class SIERRA_ENGINE_API DrawScene final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit DrawScene(const DrawSceneCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Update(const Scene& scene);

        [[nodiscard]] bool AddView(const Camera& camera, const Transform& eye, Sierra::Dimensions2D dimensions, uint32& outIndex);

        /* --- SETTER METHODS --- */
        void SetSkyboxImage(std::optional<Sierra::SampledImageID> imageID) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] Sierra::UniformBufferID GetUniformBufferID() const noexcept { return *uniformBuffers[currentFrame]->GetUniformID(); }
        [[nodiscard]] std::span<const MeshView> GetMeshes() const noexcept { return meshes; }

        [[nodiscard]] const ArenaAllocator& GetArenaAllocator() const noexcept { return assetManager->GetArenaAllocator(); }

        /* --- COPY SEMANTICS --- */
        DrawScene(const DrawScene&) = delete;
        DrawScene& operator=(const DrawScene&) = delete;

        /* --- MOVE SEMANTICS --- */
        DrawScene(DrawScene&&) noexcept = default;
        DrawScene& operator=(DrawScene&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~DrawScene() noexcept = default;

    private:
        uint32 currentFrame = 0;
        std::vector<std::unique_ptr<Sierra::Buffer>> uniformBuffers = { };

        const AssetManager* assetManager = nullptr; // Provides geometry, materials and textures, which are shared between scenes

        std::vector<MeshView> meshes = { };
        std::unordered_map<MaterialID, uint32> materialIndices = { };
        std::unique_ptr<Sierra::Sampler> materialSampler = nullptr;

        std::optional<Sierra::SampledImageID> skyboxImageID = std::nullopt; // Equirectangular image
        std::unique_ptr<Sierra::Sampler> skyboxSampler = nullptr;

    };

    // View, which has been added to a draw scene, and which tasks draw the scene from
    struct DrawSceneView
    {
        const DrawScene& drawScene;
        uint32 viewIndex = 0;
    };

}
