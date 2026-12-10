//
// Created by Nikolay Kanchevski on 12.11.26.
//

#include "VulkanWaylandSurface.h"

#include "../../../Windowing/Linux/Wayland/WaylandWindow.h"

namespace Sierra
{

    VkResult CreateVulkanWaylandSurface(const VulkanInstance& instance, const Window& window, VkSurfaceKHR& outSurface)
    {
        const WaylandWindow& waylandWindow = static_cast<const WaylandWindow&>(window);

        // Set up surface create info
        const VkWaylandSurfaceCreateInfoKHR surfaceCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR,
            .display = waylandWindow.GetDisplay(),
            .surface = waylandWindow.GetSurface()
        };

        // Create surface
        return instance.GetFunctionTable().vkCreateWaylandSurfaceKHR(instance.GetVulkanInstance(), &surfaceCreateInfo, nullptr, &outSurface);
    }

}
