//
// Created by Nikolay Kanchevski on 12.6.26.
//
#include "ShaderAsset.h"

namespace SierraEngine
{
    /* --- CONSTRUCTORS --- */

    ShaderAsset::ShaderAsset(const ShaderAssetCreateInfo& createInfo) noexcept
    {
        if (createInfo.device.GetBackendType() != createInfo.backendType)
        {
            APP_WARNING("Cannot create shader asset, as its backing type does not match that of provided device");
            return;
        }

        const ShaderProperties& properties = createInfo.properties;

        shaderPairs.reserve(properties.entryPoints.size());
        for (const ShaderEntryPointProperties& entryPoint : properties.entryPoints)
        {
            shaderPairs.emplace_back(entryPoint.type, createInfo.device.CreateShader({
                .name = entryPoint.name,
                .shaderType = entryPoint.type,
                .code = createInfo.buffer.subspan(entryPoint.codeOffset, entryPoint.codeMemorySize)
            }));
        }
    }

    /* --- GETTER METHODS --- */

    const Sierra::Shader* ShaderAsset::GetShader(const Sierra::ShaderType type) const noexcept
    {
        const auto iterator = std::ranges::find_if(shaderPairs, [type](const ShaderPair& pair) -> bool
        {
            return pair.type == type;
        });

        return iterator != shaderPairs.end() ? iterator->shader.get() : nullptr;
    }
}
