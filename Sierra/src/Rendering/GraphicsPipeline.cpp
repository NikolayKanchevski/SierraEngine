//
// Created by Nikolay Kanchevski on 28.12.23.
//

#include "GraphicsPipeline.h"

#include "Device.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    DeviceResult Device::CreateGraphicsPipeline(const GraphicsPipelineCreateInfo& createInfo, std::unique_ptr<GraphicsPipeline>&) const
    {
        if (createInfo.pushConstantMemorySize % 4 != 0 || createInfo.pushConstantMemorySize > MAX_PUSH_CONSTANT_SIZE)
        {
            SR_ERROR("Cannot create graphics pipeline [{0}], as its push constant size of [{1}] must be a multiple of [4] and at most [{2}]", createInfo.name, createInfo.pushConstantMemorySize, MAX_PUSH_CONSTANT_SIZE);
            return DeviceResult::InvalidCreateInfo;
        }

        if (createInfo.subpassIndex >= createInfo.templateRenderPass.GetSubpassCount())
        {
            SR_ERROR("Cannot create graphics pipeline [{0}], as its subpass [{1}] does not exist in template render pass [{2}]", createInfo.name, createInfo.subpassIndex, createInfo.templateRenderPass.GetName());
            return DeviceResult::InvalidCreateInfo;
        }

        return DeviceResult::Success;
    }

}