//
// Created by Nikolay Kanchevski on 26.01.24.
//

#include "ComputePipeline.h"

#include "Device.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    DeviceResult Device::CreateComputePipeline(const ComputePipelineCreateInfo& createInfo, std::unique_ptr<ComputePipeline>&) const
    {
        if (createInfo.pushConstantMemorySize % 4 != 0 || createInfo.pushConstantMemorySize > DeviceLimits::maxPushConstantSize)
        {
            SR_ERROR("Cannot create compute pipeline [{0}], as its push constant size of [{1}] must be a multiple of [4] and at most [{2}]", createInfo.name, createInfo.pushConstantMemorySize, DeviceLimits::maxPushConstantSize);
            return DeviceResult::InvalidCreateInfo;
        }

        return DeviceResult::Success;
    }

}