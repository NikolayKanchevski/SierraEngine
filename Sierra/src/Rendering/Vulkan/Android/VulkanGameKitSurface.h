//
// Created by Nikolay Kanchevski on 15.12.23.
//

#pragma once

#include "../../../Core/Base.h"

#pragma once

#if !SR_PLATFORM_ANDROID
    #error "Including the VulkanGameKitSurface.h file is only allowed in Android builds!"
#endif

#include "../VulkanInstance.h"
#include "../../../Windowing/Window.h"

namespace Sierra
{

    [[nodiscard]] VkResult SIERRA_API CreateVulkanGameKitSurface(const VulkanInstance& instance, const Window& window, VkSurfaceKHR& outSurface);

}
