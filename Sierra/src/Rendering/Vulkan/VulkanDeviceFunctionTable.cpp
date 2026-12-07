//
// Created by Nikolay Kantchevski on 9/28/26.
//

// Include core header before engine one, which disables prototypes, so loader function is declared
#include <vulkan/vulkan_core.h>
#include "VulkanDeviceFunctionTable.h"

namespace Sierra
{

    VulkanDeviceFunctionTable LoadVulkanDeviceFunctionTable(const VkDevice device) noexcept
    {
        VulkanDeviceFunctionTable functionTable = { };

        #define SR_VULKAN_FUNCTION(name) functionTable.name = reinterpret_cast<PFN_##name>(vkGetDeviceProcAddr(device, #name));
        #include "VulkanDeviceFunctions.inl"
        #undef SR_VULKAN_FUNCTION

        return functionTable;
    }

}
