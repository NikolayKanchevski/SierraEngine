//
// Created by Nikolay Kanchevski on 27.12.23.
//

#pragma once

#include "../Shader.h"
#include "VulkanResource.h"

#include "VulkanDevice.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API VkShaderStageFlags ShaderTypeToVkShaderStageFlags(ShaderType shaderType);

    class SIERRA_API VulkanShader final : public Shader, public VulkanResource
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] VkShaderModule GetVulkanShaderModule() const { return shaderModule; }

        /* --- DESTRUCTOR --- */
        ~VulkanShader() override;

    private:
        friend class VulkanDevice;

        /* --- CONSTRUCTORS --- */
        VulkanShader() = default;

        /* --- PROPERTIES --- */
        const VulkanDevice* device = nullptr;

        VkShaderModule shaderModule = VK_NULL_HANDLE;

    };

}
