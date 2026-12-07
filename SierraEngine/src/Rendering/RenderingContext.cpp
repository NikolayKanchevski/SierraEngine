//
// Created by Nikolay Kanchevski on 27.10.25.
//

#include "RenderingContext.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    RenderingContext::RenderingContext(const RenderingContextCreateInfo& createInfo)
    {
        device = createInfo.renderingInstance.CreateDevice({ .name = "Rendering Context Device" });
        destructionScheduler = device->CreateDestructionScheduler({ .name = "Rendering Context Destruction Scheduler" });
    }

    /* --- POLLING METHODS --- */

    CommandFrame RenderingContext::Bind(Sierra::CommandBuffer& commandBuffer) const
    {
        destructionScheduler->Flush();

        return
        {
            .device = *device,
            .commandBuffer = commandBuffer,
            .destructionScheduler = *destructionScheduler
        };
    }

}