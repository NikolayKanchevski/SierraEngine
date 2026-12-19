//
// Created by Nikolay Kanchevski on 30.10.25.
//

#pragma once

#include "../DestructionScheduler.h"
#include "MetalResource.h"

#include "MetalDevice.h"

namespace Sierra
{

    class SIERRA_API MetalDestructionScheduler final : public DestructionScheduler, public MetalResource
    {
    public:
        /* --- POLLING METHODS --- */
        void QueueResource(std::unique_ptr<RenderingResource>&& resource) override;
        DeviceResult Flush() override;

    private:
        friend class MetalDevice;

        /* --- CONSTRUCTORS --- */
        MetalDestructionScheduler() = default;

        /* --- PROPERTIES --- */
        const MetalDevice* device = nullptr;

        // Resources queued since the last flush, which are yet to be given the value to wait for
        std::vector<std::unique_ptr<RenderingResource>> unscheduledResources = { };

        // Resources to destroy once the semaphore of every queue reaches the value it had when they were scheduled
        struct ResourceBatch
        {
            std::vector<MetalSemaphoreValue> semaphoreValuesToWait = { };
            std::vector<std::unique_ptr<RenderingResource>> resources = { };
        };
        std::deque<ResourceBatch> scheduledResourceBatches = { };

    };

}