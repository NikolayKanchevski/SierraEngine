//
// Created by Nikolay Kanchevski on 30.10.25.
//

#include "MetalDestructionScheduler.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    DeviceResult MetalDevice::CreateDestructionScheduler(const DestructionSchedulerCreateInfo& createInfo, std::unique_ptr<DestructionScheduler>& outDestructionScheduler) const
    {
        std::unique_ptr<MetalDestructionScheduler> destructionScheduler(new MetalDestructionScheduler());
        destructionScheduler->name = createInfo.name;
        destructionScheduler->device = this;

        outDestructionScheduler = std::move(destructionScheduler);
        return DeviceResult::Success;
    }

    /* --- POLLING METHODS --- */

    void MetalDestructionScheduler::QueueResource(std::unique_ptr<RenderingResource>&& resource)
    {
        if (resource == nullptr) return;

        // NOTE: Command buffers only get their completion values once submitted, so the one being recorded right now (which may well use the resource) has none yet, which is why it is only scheduled on the next flush
        unscheduledResources.emplace_back(std::move(resource));
    }

    DeviceResult MetalDestructionScheduler::Flush()
    {
        // Destroy resources whose value the semaphore has reached (batches are in the order they were scheduled in, so their values only ever grow)
        const u64 currentValue = device->GetSemaphore().signaledValue;
        while (!scheduledResourceBatches.empty() && scheduledResourceBatches.front().semaphoreValueToWait <= currentValue)
        {
            scheduledResourceBatches.pop_front();
        }

        // Resources queued since the last flush were used by command buffers submitted since (which flushes must therefore happen after, as they do between frames), so they are destroyed once everything submitted so far completes
        if (!unscheduledResources.empty())
        {
            scheduledResourceBatches.push_back({ .semaphoreValueToWait = device->GetLastSemaphoreSignalValue(), .resources = std::move(unscheduledResources) });
            unscheduledResources.clear();
        }

        return DeviceResult::Success;
    }

}