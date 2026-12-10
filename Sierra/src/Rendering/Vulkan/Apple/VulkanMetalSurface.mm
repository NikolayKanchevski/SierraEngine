//
// Created by Nikolay Kanchevski on 10.12.23.
//

#include "VulkanMetalSurface.h"

#if SR_PLATFORM_macOS
    #include "../../../Windowing/macOS/CocoaWindow.h"
#elif SR_PLATFORM_iOS
    #include "../../../Windowing/iOS/UIKitWindow.h"
#endif

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    VkResult CreateVulkanMetalSurface(const VulkanInstance& instance, const Window& window, VkSurfaceKHR& outSurface)
    {
        VkMetalSurfaceCreateInfoEXT surfaceCreateInfo = { .sType = VK_STRUCTURE_TYPE_METAL_SURFACE_CREATE_INFO_EXT };
        #if SR_PLATFORM_macOS
            const CocoaWindow& cocoaWindow = static_cast<const CocoaWindow&>(window);
            surfaceCreateInfo.pLayer = reinterpret_cast<CAMetalLayer*>(cocoaWindow.GetNSView().layer);
        #elif SR_PLATFORM_iOS
            const UIKitWindow& uiKitWindow = static_cast<const UIKitWindow&>(window);
            surfaceCreateInfo.pLayer = reinterpret_cast<CAMetalLayer*>(uiKitWindow.GetUIView().layer);
        #endif

        // Create surface
        return instance.GetFunctionTable().vkCreateMetalSurfaceEXT(instance.GetVulkanInstance(), &surfaceCreateInfo, nullptr, &outSurface);
    }

}