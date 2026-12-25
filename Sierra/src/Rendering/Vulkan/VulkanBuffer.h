//
// Created by Nikolay Kanchevski on 5.12.23.
//

#pragma once

#include "../Buffer.h"
#include "VulkanResource.h"

#include <vk_mem_alloc.h>
#include "VulkanDevice.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API VkBufferUsageFlags BufferUsageToVkBufferUsageFlags(BufferUsage bufferType);
    [[nodiscard]] SIERRA_API VmaMemoryUsage BufferMemoryLocationToVmaMemoryUsage(BufferMemoryLocation memoryLocation);

    class SIERRA_API VulkanBuffer final : public Buffer, public VulkanResource
    {
    public:
        /* --- POLLING METHODS --- */
        bool Flush(u64 offset, u64 memorySize) override;
        bool Invalidate(u64 offset, u64 memorySize) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] u64 GetMemorySize() const override { return memorySize; }
        [[nodiscard]] BufferUsage GetUsage() const override { return usage; }
        [[nodiscard]] void* GetMappedMemory() const override { return mappedMemory; }

        [[nodiscard]] VkBuffer GetVulkanBuffer() const { return buffer; }

        /* --- DESTRUCTOR --- */
        ~VulkanBuffer() override;

    protected:
        /* --- GETTER METHODS --- */
        [[nodiscard]] std::optional<BufferID> GetResourceID() const override { return resourceID; }

    private:
        friend class VulkanDevice;

        /* --- CONSTRUCTORS --- */
        VulkanBuffer() = default;

        /* --- PROPERTIES --- */
        const VulkanDevice* device = nullptr;

        VkBuffer buffer = VK_NULL_HANDLE;
        VmaAllocation allocation = VK_NULL_HANDLE;

        void* mappedMemory = nullptr;
        size memorySize = 0;
        BufferUsage usage = BufferUsage::Undefined;

        std::optional<BufferID> resourceID = std::nullopt;

    };

}
