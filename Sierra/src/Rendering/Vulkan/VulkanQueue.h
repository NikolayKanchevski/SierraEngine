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
        [[nodiscard]] QueueOperations GetOperations() const override { return description->operations; }

        [[nodiscard]] u32 GetFamily() const { return description->family; }
        [[nodiscard]] const VulkanDevice& GetDevice() const { return *device; }

        /* --- OPERATORS --- */
        [[nodiscard]] bool operator==(const VulkanQueue& other) const { return description->family == other.description->family; }
        [[nodiscard]] bool operator!=(const VulkanQueue& other) const { return !(*this == other); }

    private:
        friend class VulkanDevice;

        /* --- CONSTRUCTORS --- */
        VulkanQueue() = default;

        /* --- PROPERTIES --- */
        const VulkanDevice* device = nullptr;

        VkQueue queue = VK_NULL_HANDLE;
        std::shared_ptr<VulkanQueueDescription> description = nullptr;

    };

}