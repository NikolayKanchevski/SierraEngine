//
// Created by Nikolay Kanchevski on 28.09.26.
//

#pragma once

#include "vulkan.h"

namespace Sierra
{

    struct VulkanInstanceFunctionTable
    {
        #define SR_VULKAN_FUNCTION(name) PFN_##name name = nullptr;
        #include "VulkanInstanceFunctions.inl"
        #undef SR_VULKAN_FUNCTION
    };

    [[nodiscard]] VulkanInstanceFunctionTable SIERRA_API LoadVulkanInstanceFunctionTable(VkInstance instance) noexcept;

}
