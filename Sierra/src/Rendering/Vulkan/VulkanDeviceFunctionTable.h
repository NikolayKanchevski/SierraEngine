//
// Created by Nikolay Kanchevski on 28.09.26.
//

#pragma once

#include "vulkan.h"

namespace Sierra
{

    struct VulkanDeviceFunctionTable
    {
        #define SR_VULKAN_FUNCTION(name) PFN_##name name = nullptr;
        #include "VulkanDeviceFunctions.inl"
        #undef SR_VULKAN_FUNCTION
    };

    [[nodiscard]] SIERRA_API VulkanDeviceFunctionTable LoadVulkanDeviceFunctionTable(VkDevice device) noexcept;

}
