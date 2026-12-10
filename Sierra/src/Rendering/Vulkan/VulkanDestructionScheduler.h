//
// Created by Nikolay Kanchevski on 27.10.25.
//

#pragma once

#include "VulkanResource.h"
#include "../DestructionScheduler.h"

#include "VulkanDevice.h"

namespace Sierra
{

    class SIERRA_API VulkanDestructionScheduler final : public DestructionScheduler, public VulkanResource
    {
    public:
        /* --- POLLING METHODS --- */
        void QueueResource(std::unique_ptr<RenderingResource>&& resource) override;
        DeviceResult Flush() override;

    private:
        friend class VulkanDevice;

        /* --- CONSTRUCTORS --- */
        VulkanDestructionScheduler() = default;

        /* --- PROPERTIES --- */
        const VulkanDevice* device = nullptr;

        // Resources queued since the last flush, which are yet to be given the points to wait for
        std::vector<std::unique_ptr<RenderingResource>> unscheduledResources = { };

        // Resources to destroy once the timeline semaphore of every queue reaches the value it had when they were scheduled
        struct ResourceBatch
        {
            std::vector<VulkanSemaphoreValue> semaphoreValuesToWait = { };
            std::vector<std::unique_ptr<RenderingResource>> resources = { };
        };
        std::deque<ResourceBatch> scheduledResourceBatches = { };
    };

}