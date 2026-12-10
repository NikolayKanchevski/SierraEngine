//
// Created by Nikolay Kanchevski on 10.12.23.
//

#pragma once

#include "../../../Core/Base.h"

#if !SR_PLATFORM_APPLE
    #error "Including the VulkanMetalSurface.h file is only allowed in Apple builds!"
#endif

#include "../VulkanInstance.h"
#include "../../../Windowing/Window.h"

namespace Sierra
{
    [[nodiscard]] SIERRA_API VkResult CreateVulkanMetalSurface(const VulkanInstance& instance, const Window& window, VkSurfaceKHR& outSurface);
}
