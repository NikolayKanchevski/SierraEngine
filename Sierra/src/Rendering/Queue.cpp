//
// Created by Nikolay Kanchevski on 13.10.24.
//

#include "Queue.h"

#include "Device.h"

namespace Sierra
{

    /* --- POLLING METHODS --- */

    DeviceResult Device::CreateQueue(const QueueCreateInfo& createInfo, std::unique_ptr<Queue>&) const
    {
        if (createInfo.requirements.operations == QueueOperations::None)
        {
            SR_ERROR("Cannot create queue [{0}], as its operations must not be [QueueOperations::None]", createInfo.name);
            return DeviceResult::InvalidCreateInfo;
        }

        return DeviceResult::Success;
    }

    CommandResult Queue::SubmitCommandBuffer(const CommandBuffer& commandBuffer) const
    {
        return SubmitCommandBuffer(commandBuffer, { });
    }

    CommandResult Queue::SubmitCommandBuffer(const CommandBuffer& commandBuffer, const std::span<const std::reference_wrapper<const CommandBuffer>> commandBuffersToWait) const
    {
        for (const CommandBuffer& commandBufferToWait : commandBuffersToWait)
        {
            if (&commandBufferToWait != &commandBuffer) continue;

            SR_ERROR("Cannot submit command buffer [{0}] to queue [{1}], as it must not wait for itself", commandBuffer.GetName(), GetName());
            return CommandResult::InvalidValue;
        }

        return CommandResult::Success;
    }

    CommandResult Queue::WaitForCommandBuffer(const CommandBuffer&) const
    {
        return CommandResult::Success;
    }

}