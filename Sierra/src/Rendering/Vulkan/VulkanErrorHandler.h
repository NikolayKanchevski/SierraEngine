//
// Created by Nikolay Kanchevski on 4.10.24.
//

#pragma once

#include "../../Core/Base.h"

namespace Sierra
{
    SIERRA_API void HandleVulkanError(VkResult result, std::string_view message);
}