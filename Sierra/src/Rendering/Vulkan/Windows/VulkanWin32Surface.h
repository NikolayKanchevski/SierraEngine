//
// Created by Nikolay Kanchevski on 15.12.23.
//

#pragma once

#include "../../../Core/Base.h"

#if !SR_PLATFORM_WINDOWS
    #error "Including the VulkanWin32Surface.h file is only allowed in Windows builds!"
#endif

#include "../VulkanInstance.h"
#include "../../../Windowing/Window.h"

namespace Sierra
{

    [[nodiscard]] SIERRA_API VkResult CreateVulkanWin32Surface(const VulkanInstance& instance, const Window& window, VkSurfaceKHR& outSurface);

}
