//
// Created by Nikolay Kanchevski on 27.01.24.
//

#pragma once

#include "../ComputePipeline.h"
#include "VulkanResource.h"

#include "VulkanDevice.h"

namespace Sierra
{

    class SIERRA_API VulkanComputePipeline final : public ComputePipeline, public VulkanResource
    {
    public:
        /* --- CONSTRUCTORS --- */
        VulkanComputePipeline(const VulkanDevice& device, const ComputePipelineCreateInfo& createInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] VkPipeline GetVulkanPipeline() const { return pipeline; }
        [[nodiscard]] VkPipelineLayout GetVulkanPipelineLayout() const { return device->GetPipelineLayout(pushConstantMemorySize); }

        /* --- DESTRUCTOR --- */
        ~VulkanComputePipeline() override;

    private:
        const VulkanDevice* device = nullptr;

        VkPipeline pipeline = VK_NULL_HANDLE;
        u16 pushConstantMemorySize = 0;

    };

}
