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
        std::span<const uint8> buffer = { };
    };

    class SIERRA_ENGINE_API ShaderAsset final : public Asset
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit ShaderAsset(const ShaderAssetCreateInfo& createInfo) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] const Sierra::Shader* GetShader(Sierra::ShaderType type) const noexcept;

        [[nodiscard]] AssetType GetType() const noexcept override { return AssetType::Shader; }

        /* --- COPY SEMANTICS --- */
        ShaderAsset(const ShaderAsset&) = delete;
        ShaderAsset& operator=(const ShaderAsset&) = delete;

        /* --- MOVE SEMANTICS --- */
        ShaderAsset(ShaderAsset&&) noexcept = default;
        ShaderAsset& operator=(ShaderAsset&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~ShaderAsset() noexcept override = default;

    private:
        struct ShaderPair
        {
            Sierra::ShaderType type = Sierra::ShaderType::Undefined; // TODO: Undefined vs unknown
            std::unique_ptr<Sierra::Shader> shader = nullptr;
        };
        std::vector<ShaderPair> shaderPairs = { };

    };

}
