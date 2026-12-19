//
// Created by Nikolay Kanchevski on 27.10.25.
//

#include "VulkanDestructionScheduler.h"

#include "VulkanBuffer.h"
#include "VulkanErrors.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    DeviceResult VulkanDevice::CreateDestructionScheduler(const DestructionSchedulerCreateInfo& createInfo, std::unique_ptr<DestructionScheduler>& outDestructionScheduler) const
    {
        std::unique_ptr<VulkanDestructionScheduler> destructionScheduler(new VulkanDestructionScheduler());
        destructionScheduler->name = createInfo.name;
        destructionScheduler->device = this;

        outDestructionScheduler = std::move(destructionScheduler);
        return DeviceResult::Success;
    }

    /* --- POLLING METHODS --- */

    void VulkanDestructionScheduler::QueueResource(std::unique_ptr<RenderingResource>&& resource)
    {
        if (resource == nullptr) return;

        // NOTE: Command buffers only get their completion values once submitted, so the one being recorded right now (which may well use the resource) has none yet, which is why it is only scheduled on the next flush
        unscheduledResources.emplace_back(std::move(resource));
    }

    DeviceResult VulkanDestructionScheduler::Flush()
    {
        // Destroy resources whose every semaphore has reached its value (batches are in the order they were scheduled in, so values within each only ever grow)
        while (!scheduledResourceBatches.empty())
        {
            bool completed = true;
            for (const VulkanSemaphoreValue& semaphoreValue : scheduledResourceBatches.front().semaphoreValuesToWait)
            {
                u64 currentValue = 0;
                if (const VkResult result = device->GetFunctionTable().vkGetSemaphoreCounterValue(device->GetVulkanDevice(), semaphoreValue.semaphore, &currentValue); result != VK_SUCCESS)
                {
                    HandleVulkanResult(result, SR_FORMAT("Could not flush destruction scheduler [{0}], as reading the value of a semaphore failed", GetName()));
                    return VkResultToDeviceResult(result);
                }

                completed = currentValue >= semaphoreValue.value;
                if (!completed) break;
            }

            if (!completed) break;
            scheduledResourceBatches.pop_front();
        }

        // Resources queued since the last flush were used by command buffers submitted since (which flushes must therefore happen after, as they do between frames), so they are destroyed once everything submitted so far completes
        if (!unscheduledResources.empty())
        {
            scheduledResourceBatches.push_back({ .semaphoreValuesToWait = device->GetLastQueueSignalledSemaphoreValues(), .resources = std::move(unscheduledResources) });
            unscheduledResources.clear();
        }

        return DeviceResult::Success;
    }

}