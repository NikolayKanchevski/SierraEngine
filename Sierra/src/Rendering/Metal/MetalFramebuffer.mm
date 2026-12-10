//
// Created by Nikolay Kanchevski on 27.12.24.
//

#include "MetalFramebuffer.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    DeviceResult MetalDevice::CreateFramebuffer(const FramebufferCreateInfo& createInfo, std::unique_ptr<Framebuffer>& outFramebuffer) const
    {
        if (const DeviceResult result = Device::CreateFramebuffer(createInfo, outFramebuffer); result != DeviceResult::Success)
            return result;

        std::unique_ptr<MetalFramebuffer> framebuffer(new MetalFramebuffer());
        framebuffer->name = createInfo.name;
        framebuffer->dimensions = createInfo.dimensions;
        framebuffer->attachments = std::vector(createInfo.attachments.begin(), createInfo.attachments.end());

        outFramebuffer = std::move(framebuffer);
        return DeviceResult::Success;
    }

}