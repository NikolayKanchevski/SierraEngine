//
// Created by Nikolay Kanchevski on 13.10.24.
//

#include "VulkanQueue.h"

#include "VulkanCommandBuffer.h"
#include "VulkanErrors.h"

namespace Sierra
{

    namespace
    {
        [[nodiscard]] bool QueueDescriptionSatisfactory(const VulkanQueueDescription& description, const QueueRequirements& requirements)
        {
            if ((description.operations & requirements.operations) != std::to_underlying(requirements.operations))
                return false;

            return true;
        }

        [[nodiscard]] u32 GetQueueDescriptionScore(const VulkanQueueDescription& description, const QueueCreateInfo& createInfo)
        {
            // NOTE: Each term outweighs everything after it combined: being unused (only when an exclusive queue is preferred, as only separate VkQueues let work run concurrently on
            // the GPU), then fewer operations beyond those requested (so queues of more capable families are left to those that need them), then fewer users
            u32 score = 0;
            if (createInfo.preferredSharing == QueueSharing::Exclusive && description.referenceCount == 0)
                score += 10'000;

            const u8 extraOperations = static_cast<u8>(std::to_underlying(description.operations) & ~std::to_underlying(createInfo.requirements.operations));
            score += static_cast<u32>(3 - std::popcount(extraOperations)) * 1'000;

            score += 999 - glm::min(description.referenceCount, 999U);
            return score;
        }
    }

    /* --- CONSTRUCTORS --- */

    DeviceResult VulkanDevice::CreateQueue(const QueueCreateInfo& createInfo, std::unique_ptr<Queue>& outQueue) const
    {
        if (const DeviceResult result = Device::CreateQueue(createInfo, outQueue); result != DeviceResult::Success)
            return result;

        std::optional<u32> selectedDescriptionIndex = std::nullopt;
        {
            u32 selectedDescriptionScore = 0;
            for (u32 i = 0; i < queueDescriptions.size(); i++)
            {
                const VulkanQueueDescription& description = queueDescriptions[i];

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

        std::unique_ptr<VulkanQueue> queue(new VulkanQueue());
        queue->name = createInfo.name;
        queue->device = this;
        queue->queueIndex = *selectedDescriptionIndex;

        outQueue = std::move(queue);
        return DeviceResult::Success;
    }

    /* --- POLLING METHODS --- */

    CommandResult VulkanQueue::SubmitCommandBuffer(const CommandBuffer& commandBuffer, const std::span<const std::reference_wrapper<const CommandBuffer>> commandBuffersToWait) const
    {
        if (const CommandResult result = Queue::SubmitCommandBuffer(commandBuffer, commandBuffersToWait); result != CommandResult::Success)
            return result;

        const VulkanCommandBuffer& vulkanCommandBuffer = static_cast<const VulkanCommandBuffer&>(commandBuffer);
        if ((GetOperations() | vulkanCommandBuffer.GetOperations()) != GetOperations())
        {
            SR_ERROR("Cannot submit command buffer [{0}] to queue [{1}], as the queue does not support all operations recorded in it", vulkanCommandBuffer.GetName(), GetName());
            return CommandResult::InvalidValue;
        }

        if (vulkanCommandBuffer.GetQueueFamily() != GetFamily())
        {
            SR_ERROR("Cannot submit command buffer [{0}] to queue [{1}], as it was created for a queue of a different family", vulkanCommandBuffer.GetName(), GetName());
            return CommandResult::InvalidValue;
        }

        // Swapchain images used within it must have been acquired first, and only the latest point of every semaphore needs to be waited for
        std::vector<VulkanSemaphoreValue> semaphoresToWait(vulkanCommandBuffer.GetAcquisitionSemaphoreValues().begin(), vulkanCommandBuffer.GetAcquisitionSemaphoreValues().end());
        for (const std::reference_wrapper<const CommandBuffer> commandBufferToWaitReference : commandBuffersToWait)
        {
            const VulkanCommandBuffer& vulkanCommandBufferToWait = static_cast<const VulkanCommandBuffer&>(commandBufferToWaitReference.get());

            // Command buffers which have never been submitted have nothing to wait for
            const VulkanSemaphoreValue& completionSemaphoreValue = vulkanCommandBufferToWait.GetCompletionSemaphoreValue();
            if (completionSemaphoreValue.semaphore == VK_NULL_HANDLE) continue;

            const auto iterator = std::ranges::find_if(semaphoresToWait, [&completionSemaphoreValue](const VulkanSemaphoreValue& semaphoreValue) -> bool { return semaphoreValue.semaphore == completionSemaphoreValue.semaphore; });
            if (iterator == semaphoresToWait.end()) semaphoresToWait.emplace_back(completionSemaphoreValue);
            else iterator->value = glm::max(iterator->value, completionSemaphoreValue.value);
        }

        // Submit command buffer, which gives it the point of the timeline of the queue to wait for to know it has completed
        const VkCommandBuffer vkCommandBuffer = vulkanCommandBuffer.GetVulkanCommandBuffer();
        VulkanSemaphoreValue completionSemaphoreValue = { };
        if (const VkResult result = device->SubmitToQueue({ .queueIndex = queueIndex, .semaphoresToWait = semaphoresToWait, .commandBuffers = { &vkCommandBuffer, 1 } }, completionSemaphoreValue); result != VK_SUCCESS)
        {
            HandleVulkanResult(result, SR_FORMAT("Could not submit command buffer [{0}] to queue [{1}]", vulkanCommandBuffer.GetName(), GetName()));
            return VkResultToCommandResult(result);
        }

        vulkanCommandBuffer.completionSemaphoreValue = completionSemaphoreValue;
        device->SetResourceName(vkCommandBuffer, VK_OBJECT_TYPE_COMMAND_BUFFER, SR_FORMAT("{0} - {1}", vulkanCommandBuffer.GetName(), completionSemaphoreValue.value));
        return CommandResult::Success;
    }

    CommandResult VulkanQueue::WaitForCommandBuffer(const CommandBuffer& commandBuffer) const
    {
        if (const CommandResult result = Queue::WaitForCommandBuffer(commandBuffer); result != CommandResult::Success)
            return result;

        const VulkanCommandBuffer& vulkanCommandBuffer = static_cast<const VulkanCommandBuffer&>(commandBuffer);

        // Command buffers which have never been submitted have nothing to wait for (and ones which have been begun again since were waited for prior to that, as they must not be pending to be begun)
        const VulkanSemaphoreValue& completionSemaphoreValue = vulkanCommandBuffer.GetCompletionSemaphoreValue();
        if (completionSemaphoreValue.semaphore == VK_NULL_HANDLE) return CommandResult::Success;

        // Set up wait info
        const VkSemaphoreWaitInfo waitInfo
        {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO,
            .semaphoreCount = 1,
            .pSemaphores = &completionSemaphoreValue.semaphore,
            .pValues = &completionSemaphoreValue.value
        };

        // Wait for semaphore
        if (const VkResult result = device->GetFunctionTable().vkWaitSemaphores(device->GetVulkanDevice(), &waitInfo, std::numeric_limits<u64>::max()); result != VK_SUCCESS)
        {
            HandleVulkanResult(result, SR_FORMAT("Could not wait for command buffer [{0}] to complete", vulkanCommandBuffer.GetName()));
            return VkResultToCommandResult(result);
        }

        return CommandResult::Success;
    }

    /* --- DESTRUCTOR --- */

    VulkanQueue::~VulkanQueue()
    {
        device->GetQueueDescriptions()[queueIndex].referenceCount--;
    }

}