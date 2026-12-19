//
// Created by Nikolay Kanchevski on 27.10.25.
//

#include "RenderingContext.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    RenderingContext::RenderingContext(const RenderingContextCreateInfo& createInfo)
    {
        APP_THROW_IF(createInfo.renderingInstance.CreateDevice({ .name = "Rendering Context Device", .optionalFeatures = Sierra::DeviceFeatures::TimestampQueries | Sierra::DeviceFeatures::WireframeShading }, device) != Sierra::InstanceResult::Success, Sierra::InvalidOperationError("Could not create rendering context device"));
        APP_THROW_IF(device->CreateDestructionScheduler({ .name = "Rendering Context Destruction Scheduler" }, destructionScheduler) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError("Could not create rendering context destruction scheduler"));
    }

    /* --- POLLING METHODS --- */

    CommandFrame RenderingContext::Bind(Sierra::CommandBuffer& commandBuffer) const
    {
        static_cast<void>(destructionScheduler->Flush()); // Failure is logged, and unflushed resources are retried next time

        return
        {
            .device = *device,
            .commandBuffer = commandBuffer,
            .destructionScheduler = *destructionScheduler
        };
    }

}