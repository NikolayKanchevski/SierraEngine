//
// Created by Nikolay Kanchevski on 13.10.24.
//

#pragma once

#include "../Queue.h"
#include "VulkanResource.h"

#include "VulkanDevice.h"

namespace Sierra
{

    class SIERRA_API VulkanQueue final : public Queue, public VulkanResource
    {
    public:
        /* --- POLLING METHODS --- */
        DeviceResult CreateCommandBuffer(const CommandBufferCreateInfo& createInfo, std::unique_ptr<CommandBuffer>& outCommandBuffer) const override;
        [[nodiscard]] CommandResult SubmitCommandBuffer(const CommandBuffer& commandBuffer, std::span<const std::reference_wrapper<const CommandBuffer>> commandBuffersToWait) const override;
        CommandResult WaitForCommandBuffer(const CommandBuffer& commandBuffer) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] QueueOperations GetOperations() const override { return GetDescription().operations; }

        [[nodiscard]] u32 GetFamily() const { return GetDescription().family; }
        [[nodiscard]] const VulkanDevice& GetDevice() const { return *device; }
        [[nodiscard]] const VulkanQueueDescription& GetDescription() const { return device->GetQueueDescriptions()[queueIndex]; }

        /* --- OPERATORS --- */
        [[nodiscard]] bool operator==(const VulkanQueue& other) const { return device == other.device && queueIndex == other.queueIndex; }
        [[nodiscard]] bool operator!=(const VulkanQueue& other) const { return !(*this == other); }

        /* --- DESTRUCTOR --- */
        ~VulkanQueue() override;

    private:
        friend class VulkanDevice;

        /* --- CONSTRUCTORS --- */
        VulkanQueue() = default;

        /* --- PROPERTIES --- */
        const VulkanDevice* device = nullptr;
        u32 queueIndex = 0;

    };

}