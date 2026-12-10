//
// Created by Nikolay Kanchevski on 15.12.23.
//

#include "VulkanWin32Surface.h"

#include "../../../Windowing/Windows/Win32Window.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    VkResult CreateVulkanWin32Surface(const VulkanInstance& instance, const Window& window, VkSurfaceKHR& outSurface)
    {
        const Win32Window& win32Window = static_cast<const Win32Window&>(window);

        // Set up surface create info
        const VkWin32SurfaceCreateInfoKHR surfaceCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR,
            .hinstance = win32Window.GetHInstance(),
            .hwnd = win32Window.GetHwnd()
        };

        // Create surface
        return instance.GetFunctionTable().vkCreateWin32SurfaceKHR(instance.GetVulkanInstance(), &surfaceCreateInfo, nullptr, &outSurface);
    }

}