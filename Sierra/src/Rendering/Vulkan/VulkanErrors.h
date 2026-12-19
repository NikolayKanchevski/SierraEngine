//
// Created by Nikolay Kanchevski on 4.10.24.
//

#pragma once

#include "vulkan.h"

namespace Sierra
{
    SIERRA_API void HandleVulkanResult(VkResult result, std::string_view message);
}