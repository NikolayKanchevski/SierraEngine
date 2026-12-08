//
// Created by Nikolay Kanchevski on 8.11.24.
//

#pragma once

#include <Sierra/src/Rendering/Sampler.h>

#include "../../Rendering/Primitives/Vertex.h"
#include "../Textures/ImageLoader.h"
#include "../Materials/MaterialSerializer.h"

namespace SierraEngine
{

    struct ModelLoadInfo
    {
        Sierra::Stream& stream;
    };

    struct ModelNode
    {
        std::string name = { };
        std::vector<u32> meshIndices = { };

        std::vector<ModelNode> children = { };
    };

    struct ModelMesh
    {
        u32 vertexOffset = 0;
        u32 vertexCount = 0;

        u32 indexOffset = 0;
        u32 indexCount = 0;

        std::optional<u32> materialIndex = std::nullopt;
    };

    struct ModelTexture
    {
        std::string name = { };

        u32 imageIndex = 0;
        Sierra::SamplerFilter filter = Sierra::SamplerFilter::Linear;
    };

    struct ModelMaterial
    {
        std::string name = { };

        MaterialAlbedo albedo = { };
        std::optional<size> albedoTextureIndex = { };

        MaterialSpecular specular = { };
        std::optional<size> specularTextureIndex = { };

        MaterialNormal normal = { };
        std::optional<size> normalTextureIndex = { };

        AlphaMode alphaMode = AlphaMode::Opaque;
        CullMode cullMode = CullMode::SingleSided;
    };

    struct LoadedModel
    {
        std::vector<ModelNode> nodes = { };

        std::vector<Vertex> vertices = { };
        std::vector<u32> indices = { };
        std::vector<ModelMesh> meshes = { };

        std::vector<LoadedImage> images = { };
        std::vector<ModelTexture> textures = { };
        std::vector<ModelMaterial> materials = { };
    };

    class SIERRA_ENGINE_API ModelLoader
    {
    public:
        /* --- POLLING METHODS --- */
        [[nodiscard]] virtual std::optional<LoadedModel> Load(const ModelLoadInfo& loadInfo) const = 0;

        /* --- COPY SEMANTICS --- */
        ModelLoader(const ModelLoader&) = delete;
        ModelLoader& operator=(const ModelLoader&) = delete;

        /* --- DESTRUCTOR --- */
        virtual ~ModelLoader() noexcept = default;

    protected:
        /* --- CONSTRUCTORS --- */
        ModelLoader() noexcept = default;

        /* --- MOVE SEMANTICS --- */
        ModelLoader(ModelLoader&&) noexcept = default;
        ModelLoader& operator=(ModelLoader&&) noexcept = default;

    };

}