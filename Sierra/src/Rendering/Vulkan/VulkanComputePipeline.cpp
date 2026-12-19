//
// Created by Nikolay Kanchevski on 27.01.24.
//

#include "VulkanComputePipeline.h"

#include "VulkanShader.h"

#include "VulkanErrors.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    DeviceResult VulkanDevice::CreateComputePipeline(const ComputePipelineCreateInfo& createInfo, std::unique_ptr<ComputePipeline>& outComputePipeline) const
    {
        if (const DeviceResult result = Device::CreateComputePipeline(createInfo, outComputePipeline); result != DeviceResult::Success)
            return result;

        std::unique_ptr<VulkanComputePipeline> computePipeline(new VulkanComputePipeline());
        computePipeline->name = createInfo.name;
        computePipeline->device = this;
        computePipeline->pushConstantMemorySize = createInfo.pushConstantMemorySize;

        const VulkanShader& vulkanComputeShader = static_cast<const VulkanShader&>(createInfo.computeShader);

        // Set up only shader stage
        const VkPipelineShaderStageCreateInfo shaderStageCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_COMPUTE_BIT,
            .module = vulkanComputeShader.GetVulkanShaderModule(),
            .pName = "main"
        };

        // Set up compute pipeline create info
        const VkComputePipelineCreateInfo computePipelineCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
            .stage = shaderStageCreateInfo,
            .layout = GetPipelineLayout(createInfo.pushConstantMemorySize),
            .basePipelineHandle = VK_NULL_HANDLE,
            .basePipelineIndex = -1
        };

        // Create pipeline
        if (const VkResult result = GetFunctionTable().vkCreateComputePipelines(GetVulkanDevice(), VK_NULL_HANDLE, 1, &computePipelineCreateInfo, nullptr, &computePipeline->pipeline); result != VK_SUCCESS)
        {
            HandleVulkanResult(result, SR_FORMAT("Could not create compute pipeline [{0}]", createInfo.name));
            return VkResultToDeviceResult(result);
        }

        outComputePipeline = std::move(computePipeline);
        return DeviceResult::Success;
    }

    /* --- DESTRUCTOR --- */

    VulkanComputePipeline::~VulkanComputePipeline()
    {
        device->GetFunctionTable().vkDestroyPipeline(device->GetVulkanDevice(), pipeline, nullptr);
    }

}