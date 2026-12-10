//
// Created by Nikolay Kanchevski on 15.12.23.
//

#include "VulkanGameKitSurface.h"

#include "../../../Windowing/Android/GameKitWindow.h"

namespace Sierra
{

    VkResult CreateVulkanGameKitSurface(const VulkanInstance& instance, const Window& window, VkSurfaceKHR& outSurface)
    {
        const GameKitWindow& gameKitWindow = static_cast<const GameKitWindow&>(window);

        // Set up surface create info
        const VkAndroidSurfaceCreateInfoKHR surfaceCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR,
            .window = gameKitWindow.GetNativeWindow()
        };

        // Create surface
        return instance.GetFunctionTable().vkCreateAndroidSurfaceKHR(instance.GetVulkanInstance(), &surfaceCreateInfo, nullptr, &outSurface);
    }

}