//
// Created by Nikolay Kanchevski on 03.07.24.
//

#pragma once

#include "AssetID.h"

#include "MeshAsset.h"
#include "ModelAsset.h"
#include "MaterialAsset.h"
#include "TextureAsset.h"
#include "ShaderAsset.h"

#include "../Rendering/RenderingContext.h"
#include "../Rendering/Objects/ArenaAllocator.h"

namespace SierraEngine
{

    class SIERRA_ENGINE_API AssetManager
    {
    public:
        /* --- POLLING METHODS --- */
        virtual void Update(const CommandFrame& commandFrame) = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual const AssetMetadata* GetMetadata(AssetID ID) const = 0;
        [[nodiscard]] virtual const TextureAsset* GetTexture(TextureID ID) const = 0;
        [[nodiscard]] virtual const MaterialAsset* GetMaterial(MaterialID ID) const = 0;
        [[nodiscard]] virtual const MeshAsset* GetMesh(MeshID ID) const = 0;
        [[nodiscard]] virtual const ModelAsset* GetModel(ModelID ID) const = 0;
        [[nodiscard]] virtual const ShaderAsset* GetShader(ShaderID ID) const = 0;

        [[nodiscard]] virtual const ArenaAllocator& GetArenaAllocator() const = 0;
        [[nodiscard]] virtual const Sierra::Sampler& GetSampler(TextureID textureID) const = 0;

        /* --- COPY SEMANTICS --- */
        AssetManager(const AssetManager&) = delete;
        AssetManager& operator=(const AssetManager&) = delete;

        /* --- DESTRUCTOR --- */
        virtual ~AssetManager() = default;

    protected:
        /* --- CONSTRUCTORS --- */
        AssetManager() = default;

    };

}
