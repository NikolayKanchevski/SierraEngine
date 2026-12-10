//
// Created by Nikolay Kanchevski on 13.11.24.
//

#include "Framebuffer.h"

#include "Device.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    DeviceResult Device::CreateFramebuffer(const FramebufferCreateInfo& createInfo, std::unique_ptr<Framebuffer>&) const
    {
        if (createInfo.dimensions.width == 0 || createInfo.dimensions.height == 0 || createInfo.attachments.empty())
        {
            SR_ERROR("Cannot create framebuffer [{0}], as its dimensions must not be [0] and its attachments must not be empty", createInfo.name);
            return DeviceResult::InvalidCreateInfo;
        }

        const DeviceLimits limits = GetLimits();
        if (createInfo.dimensions.width > limits.maxFramebufferWidth || createInfo.dimensions.height > limits.maxFramebufferHeight)
        {
            SR_ERROR("Cannot create framebuffer [{0}], as its dimensions of [{1}x{2}] exceed the max of [{3}x{4}] of device [{5}]", createInfo.name, createInfo.dimensions.width, createInfo.dimensions.height, limits.maxFramebufferWidth, limits.maxFramebufferHeight, GetName());
            return DeviceResult::LimitExceeded;
        }

        return DeviceResult::Success;
    }

    /* --- GETTER METHODS --- */

    u32 Framebuffer::GetWidth() const
    {
        return GetDimensions().width;
    }

    u32 Framebuffer::GetHeight() const
    {
        return GetDimensions().height;
    }

}