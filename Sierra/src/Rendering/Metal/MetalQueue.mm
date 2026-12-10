//
// Created by Nikolay Kanchevski on 15.10.24.
//

#include "MetalQueue.h"

#include "MetalCommandBuffer.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    DeviceResult MetalDevice::CreateQueue(const QueueCreateInfo& createInfo, std::unique_ptr<Queue>& outQueue) const
    {
        if (const DeviceResult result = Device::CreateQueue(createInfo, outQueue); result != DeviceResult::Success)
            return result;

        std::unique_ptr<MetalQueue> queue(new MetalQueue());
        queue->name = createInfo.name;
        queue->device = this;

        queue->semaphoreListener = [[MTLSharedEventListener alloc] initWithDispatchQueue: dispatch_get_global_queue(QOS_CLASS_USER_INTERACTIVE, 0)];
        if (queue->semaphoreListener == nil)
        {
            SR_ERROR("Could not create queue [{0}], as creation of its semaphore listener failed", createInfo.name);
            return DeviceResult::Unknown;
        }

        outQueue = std::move(queue);
        return DeviceResult::Success;
    }

    /* --- POLLING METHODS --- */

    CommandResult MetalQueue::SubmitCommandBuffer(const CommandBuffer& commandBuffer, std::span<const std::reference_wrapper<const CommandBuffer>> commandBuffersToWait) const
    {
        if (const CommandResult result = Queue::SubmitCommandBuffer(commandBuffer, commandBuffersToWait); result != CommandResult::Success)
            return result;

        const MetalCommandBuffer& metalCommandBuffer = static_cast<const MetalCommandBuffer&>(commandBuffer);

        // Determine what value to wait for
        u64 waitValue = 0;
        for (const std::reference_wrapper<const CommandBuffer> commandBufferToWaitReference : commandBuffersToWait)
        {
            const MetalCommandBuffer& metalCommandBufferToWait = static_cast<const MetalCommandBuffer&>(commandBufferToWaitReference.get());
            waitValue = glm::max(waitValue, metalCommandBufferToWait.GetCompletionSemaphoreSignalValue()); // Command buffers which have never been submitted have a value of 0, which needs no waiting for
        }

        // Submit command buffer, which gives it the value to wait for to know it has completed
        metalCommandBuffer.completionSemaphoreSignalValue = device->CommitCommandBuffer(metalCommandBuffer.GetMetalCommandBuffer(), waitValue);
        return CommandResult::Success;
    }

    CommandResult MetalQueue::WaitForCommandBuffer(const CommandBuffer& commandBuffer) const
    {
        if (const CommandResult result = Queue::WaitForCommandBuffer(commandBuffer); result != CommandResult::Success)
            return result;

        const MetalCommandBuffer& metalCommandBuffer = static_cast<const MetalCommandBuffer&>(commandBuffer);
        const u64 waitValue = metalCommandBuffer.GetCompletionSemaphoreSignalValue();

        // If command buffer has already been completed, there is nothing to wait for
        const id<MTLSharedEvent> semaphore = device->GetSemaphore();
        if (semaphore.signaledValue >= waitValue) return CommandResult::Success;

        // Otherwise, have the semaphore notify us once it reaches the completion value of the command buffer
        const dispatch_semaphore_t completionSemaphore = dispatch_semaphore_create(0);
        [semaphore notifyListener: semaphoreListener atValue: waitValue block: ^(id<MTLSharedEvent>, u64)
        {
            dispatch_semaphore_signal(completionSemaphore);
        }];

        // Put thread to sleep until then (value is checked once more, in case it was reached right before the notification was registered)
        if (semaphore.signaledValue < waitValue) dispatch_semaphore_wait(completionSemaphore, DISPATCH_TIME_FOREVER);
        dispatch_release(completionSemaphore);
        return CommandResult::Success;
    }

    /* --- DESTRUCTOR --- */

    MetalQueue::~MetalQueue()
    {
        [semaphoreListener release];
    }

}