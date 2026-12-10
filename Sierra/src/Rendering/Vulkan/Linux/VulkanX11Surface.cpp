//
// Created by Nikolay Kanchevski on 15.12.23.
//

#include "VulkanX11Surface.h"

#include "../../../Windowing/Linux/X11/X11Window.h"

namespace Sierra
{

    VkResult CreateVulkanX11Surface(const VulkanInstance& instance, const Window& window, VkSurfaceKHR& outSurface)
    {
        const X11Window& x11Window = static_cast<const X11Window&>(window);

        // Set up surface create info
        const VkXlibSurfaceCreateInfoKHR surfaceCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR,
            .dpy = x11Window.GetDisplay(),
            .window = x11Window.GetX11Window()
        };

        // Create surface
        return instance.GetFunctionTable().vkCreateXlibSurfaceKHR(instance.GetVulkanInstance(), &surfaceCreateInfo, nullptr, &outSurface);
    }

}