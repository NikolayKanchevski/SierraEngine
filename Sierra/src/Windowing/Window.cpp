//
// Created by Nikolay Kanchevski on 15.08.23.
//

#include "Window.h"

#include "WindowManager.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    WindowResult WindowManager::CreateWindow(const WindowCreateInfo& createInfo, std::unique_ptr<Window>&) const
    {
        if (createInfo.dimensions.width == 0 || createInfo.dimensions.height == 0)
        {
            SR_ERROR("Cannot create window [{0}], as its dimensions must not be [0]", createInfo.title);
            return WindowResult::InvalidCreateInfo;
        }

        return WindowResult::Success;
    }

    /* --- GETTER METHODS --- */

    u32 Window::GetWidth() const
    {
        return GetDimensions().width;
    }

    u32 Window::GetHeight() const
    {
        return GetDimensions().height;
    }

    u32 Window::GetFramebufferWidth() const
    {
        return GetFramebufferDimensions().width;
    }

    u32 Window::GetFramebufferHeight() const
    {
        return GetFramebufferDimensions().height;
    }

    /* --- CONVERSIONS --- */

    std::string_view WindowResultToString(const WindowResult result)
    {
        switch (result)
        {
            case WindowResult::Unknown:               return "Unknown";
            case WindowResult::Success:               return "Success";
            case WindowResult::InvalidCreateInfo:     return "Invalid create info";
            case WindowResult::UnsupportedFeature:    return "Unsupported feature";
        }

        std::unreachable();
    }

}
