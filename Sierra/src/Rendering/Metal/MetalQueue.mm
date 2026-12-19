//
// Created by Nikolay Kanchevski on 15.10.24.
//

#include "MetalQueue.h"

#include "MetalCommandBuffer.h"

namespace Sierra
{

    namespace
    {
        [[nodiscard]] bool QueueDescriptionSatisfactory(const MetalQueueDescription& description, const QueueRequirements& requirements)
        {
            if ((description.operations & requirements.operations) != std::to_underlying(requirements.operations))
                return false;

            return true;
        }

        [[nodiscard]] u32 GetQueueDescriptionScore(const MetalQueueDescription& description, const QueueCreateInfo& createInfo)
        {
            // NOTE: Each term outweighs everything after it combined: being unused (only when an exclusive queue is preferred, as only separate command queues let work run concurrently on
            // the GPU), then fewer operations beyond those requested (so queues of more capable families are left to those that need them), then fewer users
            u32 score = 0;
            if (createInfo.preferredSharing == QueueSharing::Exclusive && description.referenceCount == 0) score += 10'000;

            const u8 extraOperations = static_cast<u8>(std::to_underlying(description.operations) & ~std::to_underlying(createInfo.requirements.operations));
            score += static_cast<u32>(3 - std::popcount(extraOperations)) * 1'000;

            score += 999 - glm::min(description.referenceCount, 999U);
            return score;
        }
    }

    /* --- CONSTRUCTORS --- */

    DeviceResult MetalDevice::CreateQueue(const QueueCreateInfo& createInfo, std::unique_ptr<Queue>& outQueue) const
    {
        if (const DeviceResult result = Device::CreateQueue(createInfo, outQueue); result != DeviceResult::Success)
            return result;

        std::optional<u32> selectedDescriptionIndex = std::nullopt;
        {
            u32 selectedDescriptionScore = 0;
            for (u32 i = 0; i < queueDescriptions.size(); i++)
            {
                const MetalQueueDescription& description = queueDescriptions[i];

                if (!QueueDescriptionSatisfactory(description, createInfo.requirements))
                    continue;

                const u32 score = GetQueueDescriptionScore(description, createInfo);
                if (!selectedDescriptionIndex.has_value() || selectedDescriptionScore < score)
                {
                    selectedDescriptionIndex = i;
                    selectedDescriptionScore = score;
                }
            }

            if (selectedDescriptionIndex.has_value())
                queueDescriptions[*selectedDescriptionIndex].referenceCount++;
        }

        if (!selectedDescriptionIndex.has_value())
        {
            SR_ERROR("Cannot create queue [{0}], as device [{1}] has no queues supporting its operations", createInfo.name, GetName());
            return DeviceResult::UnsupportedFeature;
        }

        std::unique_ptr<MetalQueue> queue(new MetalQueue());
        queue->name = createInfo.name;
        queue->device = this;
        queue->queueIndex = *selectedDescriptionIndex;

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
        if (metalCommandBuffer.GetQueue().queueIndex != queueIndex || &metalCommandBuffer.GetQueue().GetDevice() != device)
        {
            SR_ERROR("Cannot submit command buffer [{0}] to queue [{1}], as it was created for a different queue", metalCommandBuffer.GetName(), GetName());
            return CommandResult::InvalidValue;
        }

        // Only the latest point of every semaphore needs to be waited for
        std::vector<MetalSemaphoreValue> semaphoresToWait = { };
        for (const std::reference_wrapper<const CommandBuffer> commandBufferToWaitReference : commandBuffersToWait)
        {
            const MetalCommandBuffer& metalCommandBufferToWait = static_cast<const MetalCommandBuffer&>(commandBufferToWaitReference.get());

            // Command buffers which have never been submitted have nothing to wait for
            const MetalSemaphoreValue& completionSemaphoreValue = metalCommandBufferToWait.GetCompletionSemaphoreValue();
            if (completionSemaphoreValue.semaphore == nil) continue;

            const auto iterator = std::ranges::find_if(semaphoresToWait, [&completionSemaphoreValue](const MetalSemaphoreValue& semaphoreValue) -> bool { return semaphoreValue.semaphore == completionSemaphoreValue.semaphore; });
            if (iterator == semaphoresToWait.end()) semaphoresToWait.emplace_back(completionSemaphoreValue);
            else iterator->value = glm::max(iterator->value, completionSemaphoreValue.value);
        }

        // Submit command buffer, which gives it the point of the semaphore of the queue to wait for to know it has completed
        MetalSemaphoreValue completionSemaphoreValue = { };
        if (!device->SubmitToQueue({ .queueIndex = queueIndex, .semaphoresToWait = semaphoresToWait, .commandBuffer = metalCommandBuffer.GetMetalCommandBuffer() }, completionSemaphoreValue))
        {
            SR_ERROR("Could not submit command buffer [{0}] to queue [{1}], as creation of the command buffer waiting for its dependencies failed", metalCommandBuffer.GetName(), GetName());
            return CommandResult::Unknown;
        }

        metalCommandBuffer.completionSemaphoreValue = completionSemaphoreValue;
        return CommandResult::Success;
    }

    CommandResult MetalQueue::WaitForCommandBuffer(const CommandBuffer& commandBuffer) const
    {
        if (const CommandResult result = Queue::WaitForCommandBuffer(commandBuffer); result != CommandResult::Success)
            return result;

        const MetalCommandBuffer& metalCommandBuffer = static_cast<const MetalCommandBuffer&>(commandBuffer);

        // Command buffers which have never been submitted, or have already completed, have nothing to wait for
        const id<MTLSharedEvent> semaphore = metalCommandBuffer.GetCompletionSemaphoreValue().semaphore;
        const u64 waitValue = metalCommandBuffer.GetCompletionSemaphoreValue().value;
        if (semaphore == nil || semaphore.signaledValue >= waitValue) return CommandResult::Success;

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
        device->GetQueueDescriptions()[queueIndex].referenceCount--;
        [semaphoreListener release];
    }

}