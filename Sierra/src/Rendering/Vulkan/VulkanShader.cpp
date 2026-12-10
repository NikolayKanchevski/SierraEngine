//
// Created by Nikolay Kanchevski on 27.12.23.
//

#include "VulkanShader.h"

#include "VulkanErrorHandler.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    VkShaderStageFlags ShaderTypeToVkShaderStageFlags(const ShaderType shaderType)
    {
        switch (shaderType)
        {
            case ShaderType::Vertex:        return VK_SHADER_STAGE_VERTEX_BIT;
            case ShaderType::Fragment:      return VK_SHADER_STAGE_FRAGMENT_BIT;
            case ShaderType::Compute:       return VK_SHADER_STAGE_COMPUTE_BIT;
            default:                        break;
        }

        return VK_SHADER_STAGE_ALL;
    }

    /* --- CONSTRUCTORS --- */

    DeviceResult VulkanDevice::CreateShader(const ShaderCreateInfo& createInfo, std::unique_ptr<Shader>& outShader) const
    {
        if (const DeviceResult result = Device::CreateShader(createInfo, outShader); result != DeviceResult::Success)
            return result;

        if (createInfo.code.size() % sizeof(u32) != 0)
        {
            SR_ERROR("Cannot create shader [{0}], as its SPIR-V code size of [{1}] is not a multiple of [4]", createInfo.name, createInfo.code.size());
            return DeviceResult::InvalidCreateInfo;
        }

        std::unique_ptr<VulkanShader> shader(new VulkanShader());
        shader->name = createInfo.name;
        shader->device = this;

        // Set up module create info
        const VkShaderModuleCreateInfo shaderModuleCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
            .codeSize = createInfo.code.size(),
            .pCode = reinterpret_cast<const u32*>(createInfo.code.data())
        };

        // Create shader module
        if (const VkResult result = functionTable.vkCreateShaderModule(device, &shaderModuleCreateInfo, nullptr, &shader->shaderModule); result != VK_SUCCESS)
            return ReportVulkanError(result, SR_FORMAT("Could not create shader [{0}] on device [{1}]", createInfo.name, GetName()));
        SetResourceName(shader->shaderModule, VK_OBJECT_TYPE_SHADER_MODULE, createInfo.name);

        outShader = std::move(shader);
        return DeviceResult::Success;
    }

    /* --- DESTRUCTOR --- */

    VulkanShader::~VulkanShader()
    {
        device->GetFunctionTable().vkDestroyShaderModule(device->GetVulkanDevice(), shaderModule, nullptr);
    }

}