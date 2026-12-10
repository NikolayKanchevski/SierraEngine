//
// Created by Nikolay Kanchevski on 15.12.23.
//

#pragma once

#include "../../../Core/Base.h"

#if !SR_PLATFORM_LINUX
    #error "Including the VulkanX11Surface.h file is only allowed in Linux builds!"
#endif

#include "../VulkanInstance.h"
#include "../../../Windowing/Window.h"

namespace Sierra
{

    [[nodiscard]] SIERRA_API VkResult CreateVulkanX11Surface(const VulkanInstance& instance, const Window& window, VkSurfaceKHR& outSurface);

}
