//
// Created by Nikolay Kanchevski on 12.6.26.
//

#pragma once

#include "Asset.h"

#include <Sierra/src/Rendering/Device.h>

#include "Shaders/ShaderImporter.h"

namespace SierraEngine
{

    struct ShaderAssetCreateInfo
    {
        const Sierra::Device& device;

        std::string_view name = { };
        const ShaderProperties& properties;
        Sierra::RenderingBackendType backendType = Sierra::RenderingBackendType::Undefined;
        std::span<const u8> buffer = { };
    };

    class SIERRA_ENGINE_API ShaderAsset final : public Asset
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit ShaderAsset(const ShaderAssetCreateInfo& createInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] const Sierra::Shader* GetShader(Sierra::ShaderType type) const;

        [[nodiscard]] AssetType GetType() const override { return AssetType::Shader; }

    private:
        struct ShaderPair
        {
            Sierra::ShaderType type = Sierra::ShaderType::Undefined; // TODO: Undefined vs unknown
            std::unique_ptr<Sierra::Shader> shader = nullptr;
        };
        std::vector<ShaderPair> shaderPairs = { };

    };

}
