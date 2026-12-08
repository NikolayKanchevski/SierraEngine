//
// Created by Nikolay Kantchevski on 9/28/26.
//

// Include core header before engine one, which disables prototypes, so loader function is declared
#include <vulkan/vulkan_core.h>
#include "VulkanInstanceFunctionTable.h"

namespace Sierra
{

    VulkanInstanceFunctionTable LoadVulkanInstanceFunctionTable(const VkInstance instance) noexcept
    {
        VulkanInstanceFunctionTable functionTable = { };

        #define SR_VULKAN_FUNCTION(name) functionTable.name = reinterpret_cast<PFN_##name>(vkGetInstanceProcAddr(instance, #name));
        #include "VulkanInstanceFunctions.inl"
        #undef SR_VULKAN_FUNCTION

        return functionTable;
    }

}
// TODO: DONT BUILD SLANG OR SPIRV TOOLS USE SDK