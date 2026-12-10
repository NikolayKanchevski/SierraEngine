//
// Created by Nikolay Kanchevski on 12.11.26.
//

#pragma once

#include "../../../Core/Base.h"

#if !SR_PLATFORM_LINUX
    #error "Including the VulkanWaylandSurface.h file is only allowed in Linux builds!"
#endif

#include "../VulkanInstance.h"
#include "../../../Windowing/Window.h"

namespace Sierra
{

    [[nodiscard]] SIERRA_API VkResult CreateVulkanWaylandSurface(const VulkanInstance& instance, const Window& window, VkSurfaceKHR& outSurface);

}
