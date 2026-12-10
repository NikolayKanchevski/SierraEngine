//
// Created by Nikolay Kanchevski on 6.12.23.
//

#include "Swapchain.h"

#include "Device.h"

namespace Sierra
{

    /* --- POLLING METHODS --- */

    DeviceResult Device::CreateSwapchain(const SwapchainCreateInfo& createInfo, std::unique_ptr<Swapchain>&) const
    {
        if (createInfo.window.IsClosed())
        {
            SR_ERROR("Cannot create swapchain [{0}], as its window [{1}] has been closed", createInfo.name, createInfo.window.GetTitle());
            return DeviceResult::InvalidCreateInfo;
        }

        return DeviceResult::Success;
    }

    SwapchainResult Swapchain::AcquireNextImage()
    {
        if (GetWindow().IsClosed()) return SwapchainResult::WindowClosed;
        return SwapchainResult::Success;
    }

    SwapchainResult Swapchain::Present(CommandBuffer&)
    {
        if (GetWindow().IsClosed()) return SwapchainResult::WindowClosed;
        return SwapchainResult::Success;
    }

    /* --- CONVERSIONS --- */

    std::string_view SwapchainResultToString(const SwapchainResult result)
    {
        switch (result)
        {
            case SwapchainResult::Unknown:                      return "Unknown";
            case SwapchainResult::Success:                      return "Success";
            case SwapchainResult::WindowClosed:                 return "Window closed";
            case SwapchainResult::CommandBufferNotSubmitted:    return "Command buffer not submitted";
            case SwapchainResult::SurfaceLost:                  return "Surface lost";
            case SwapchainResult::DeviceLost:                   return "Device lost";
        }

        std::unreachable();
    }

}