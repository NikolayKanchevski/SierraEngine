//
// Created by Nikolay Kanchevski on 4.10.24.
//

#include "VulkanErrors.h"

#include <vulkan/vk_enum_string_helper.h>

namespace Sierra
{

    void HandleVulkanResult(const VkResult result, const std::string_view message)
    {
        SR_ERROR("{0}: {1}", message, string_VkResult(result));
    }

}