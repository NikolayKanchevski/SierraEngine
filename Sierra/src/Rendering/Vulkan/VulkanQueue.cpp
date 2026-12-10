//
// Created by Nikolay Kanchevski on 13.10.24.
//

#include "VulkanQueue.h"

#include "VulkanCommandBuffer.h"
#include "VulkanErrorHandler.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    DeviceResult VulkanDevice::CreateQueue(const QueueCreateInfo& createInfo, std::unique_ptr<Queue>& outQueue) const
    {
        if (const DeviceResult result = Device::CreateQueue(createInfo, outQueue); result != DeviceResult::Success)
            return result;

        std::unique_ptr<VulkanQueue> queue(new VulkanQueue());
        queue->name = createInfo.name;
        queue->device = this;

        // Prefer a family no other queue uses yet if a dedicated one is requested, and otherwise (or if there is none) the least used one supporting requested operations
        const std::shared_ptr<VulkanQueueDescription>* selectedDescription = nullptr;
        if (createInfo.priority == QueuePriority::Dedicated)
        {
            for (const std::shared_ptr<VulkanQueueDescription>& queueDescription : GetQueueDescriptions())
            {
                if (queueDescription.use_count() != 1 || !(queueDescription->operations & createInfo.operations)) continue;

                selectedDescription = &queueDescription;
                break;
            }
        }

        if (selectedDescription == nullptr)
        {
            for (const std::shared_ptr<VulkanQueueDescription>& queueDescription : GetQueueDescriptions())
            {
                if (!(queueDescription->operations & createInfo.operations)) continue;
                if (selectedDescription == nullptr || queueDescription.use_count() < selectedDescription->use_count()) selectedDescription = &queueDescription;
            }
        }

        if (selectedDescription == nullptr)
        {
            SR_ERROR("Cannot create queue [{0}], as device [{1}] has no queues supporting its operations", createInfo.name, GetName());
            return DeviceResult::UnsupportedFeature;
        }

        queue->description = *selectedDescription;
        GetFunctionTable().vkGetDeviceQueue(GetVulkanDevice(), queue->description->family, 0, &queue->queue);

        outQueue = std::move(queue);
        return DeviceResult::Success;
    }

    /* --- POLLING METHODS --- */

    CommandResult VulkanQueue::SubmitCommandBuffer(const CommandBuffer& commandBuffer, const std::span<const std::reference_wrapper<const CommandBuffer>> commandBuffersToWait) const
    {
        if (const CommandResult result = Queue::SubmitCommandBuffer(commandBuffer, commandBuffersToWait); result != CommandResult::Success)
            return result;

        const VulkanCommandBuffer& vulkanCommandBuffer = static_cast<const VulkanCommandBuffer&>(commandBuffer);
        if ((description->operations | vulkanCommandBuffer.GetOperations()) != description->operations)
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
        const VkResult result = device->SubmitToQueue({ .family = GetFamily(), .semaphoresToWait = semaphoresToWait, .commandBuffers = { &vkCommandBuffer, 1 } }, completionSemaphoreValue);
        if (result != VK_SUCCESS) return ReportVulkanCommandError(result, SR_FORMAT("Could not submit command buffer [{0}] to queue [{1}]", vulkanCommandBuffer.GetName(), GetName()));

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
        const VkResult result = device->GetFunctionTable().vkWaitSemaphores(device->GetVulkanDevice(), &waitInfo, std::numeric_limits<u64>::max());
        if (result != VK_SUCCESS) return ReportVulkanCommandError(result, SR_FORMAT("Could not wait for command buffer [{0}] to complete", vulkanCommandBuffer.GetName()));

        return CommandResult::Success;
    }
}