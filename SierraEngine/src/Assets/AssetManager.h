//
// Created by Nikolay Kanchevski on 3.07.24.
//

#pragma once

#include "AssetID.h"

#include "Scenes/SceneImporter.h"
#include "Models/ModelImporter.h"
#include "Shaders/ShaderImporter.h"
#include "Textures/TextureImporter.h"
#include "Materials/MaterialImporter.h"

#include "../Rendering/RenderingContext.h"

namespace SierraEngine
{

    class SIERRA_ENGINE_API AssetManager
    {
    public:
        /* --- TYPE DEFINITIONS --- */
        template<AssetIDType IDType>
        using AssetLoadCallback = std::function<void(IDType)>;

        /* --- POLLING METHODS --- */
        virtual void Update(const DrawFrame& drawFrame) = 0;

        [[nodiscard]] virtual bool ImportTexture(ImportedTexture&& texture) = 0;
        [[nodiscard]] virtual bool ImportMaterial(ImportedMaterial&& material) = 0;
        [[nodiscard]] virtual bool ImportModel(ImportedModel&& model) = 0;
        [[nodiscard]] virtual bool ImportScene(ImportedScene&& scene) = 0;
        [[nodiscard]] virtual bool ImportShader(ImportedShader&& shader) = 0;

        /* --- COPY SEMANTICS --- */
        AssetManager(const AssetManager&) = delete;
        AssetManager& operator=(const AssetManager&) = delete;

        /* --- DESTRUCTOR --- */
        virtual ~AssetManager() noexcept = default;

    protected:
        /* --- CONSTRUCTORS --- */
        AssetManager() noexcept = default;

        /* --- MOVE SEMANTICS --- */
        AssetManager(AssetManager&&) noexcept = default;
        AssetManager& operator=(AssetManager&&) noexcept = default;

    };

}
