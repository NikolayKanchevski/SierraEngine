//
// Created by Nikolay Kanchevski on 5.12.23.
//

#include "VulkanBuffer.h"

#include "VulkanErrors.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    VkBufferUsageFlags BufferUsageToVkBufferUsageFlags(const BufferUsage bufferType)
    {
        VkBufferUsageFlags usageFlags = 0;
        if (bufferType & BufferUsage::SourceMemory)              usageFlags |= VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        if (bufferType & BufferUsage::DestinationMemory)         usageFlags |= VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        if (bufferType & BufferUsage::Uniform)                   usageFlags |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
        if (bufferType & BufferUsage::Storage)                   usageFlags |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
        if (bufferType & BufferUsage::Index)                     usageFlags |= VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
        if (bufferType & BufferUsage::Vertex)                    usageFlags |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
        if (bufferType & BufferUsage::Indirect)                  usageFlags |= VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;
        return usageFlags;
    }

    VmaMemoryUsage BufferMemoryLocationToVmaMemoryUsage(const BufferMemoryLocation memoryLocation)
    {
        switch (memoryLocation)
        {
            case BufferMemoryLocation::Host:       return VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
            case BufferMemoryLocation::Device:      return VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
        }

        std::unreachable();
    }

    /* --- CONSTRUCTORS --- */

    DeviceResult VulkanDevice::CreateBuffer(const BufferCreateInfo& createInfo, std::unique_ptr<Buffer>& outBuffer) const
    {
        if (const DeviceResult result = Device::CreateBuffer(createInfo, outBuffer); result != DeviceResult::Success)
            return result;

        std::unique_ptr<VulkanBuffer> buffer(new VulkanBuffer());
        buffer->name = createInfo.name;
        buffer->device = this;
        buffer->memorySize = createInfo.memorySize;
        buffer->usage = createInfo.usage;

        // Set up buffer create info
        const VkBufferCreateInfo bufferCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size = createInfo.memorySize,
            .usage = BufferUsageToVkBufferUsageFlags(createInfo.usage),
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE
        };

        // Set up buffer allocation info
        const VmaAllocationCreateInfo allocationCreateInfo
        {
            .flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT,
            .usage = BufferMemoryLocationToVmaMemoryUsage(createInfo.memoryLocation),
            .memoryTypeBits = std::numeric_limits<u32>::max(),
            .priority = 0.5f
        };

        // Create and allocate buffer
        if (const VkResult result = vmaCreateBuffer(vmaAllocator, &bufferCreateInfo, &allocationCreateInfo, &buffer->buffer, &buffer->allocation, nullptr); result != VK_SUCCESS)
        {
            HandleVulkanResult(result, SR_FORMAT("Could not create buffer [{0}] on device [{1}]", createInfo.name, GetName()));
            return VkResultToDeviceResult(result);
        }
        SetResourceName(buffer->buffer, VK_OBJECT_TYPE_BUFFER, createInfo.name);

        // Map and reset memory if CPU-visible, flushing reset, so it is not written back over what device later writes to non-coherent memory
        if (createInfo.memoryLocation == BufferMemoryLocation::Host)
        {
            if (const VkResult result = vmaMapMemory(vmaAllocator, buffer->allocation, &buffer->mappedMemory); result != VK_SUCCESS)
            {
                HandleVulkanResult(result, SR_FORMAT("Could not map memory of buffer [{0}] on device [{1}]", createInfo.name, GetName()));
                return VkResultToDeviceResult(result);
            }

            std::memset(buffer->mappedMemory, 0, createInfo.memorySize);
            static_cast<void>(vmaFlushAllocation(vmaAllocator, buffer->allocation, 0, VK_WHOLE_SIZE));
        }

        // Make buffer accessible from shaders, for whichever of its usages they can access it with
        if (createInfo.usage & (BufferUsage::Uniform | BufferUsage::Storage))
        {
            buffer->resourceID = resourceTable.AddBuffer(createInfo.usage & BufferUsage::Uniform ? buffer->buffer : VK_NULL_HANDLE, createInfo.usage & BufferUsage::Storage ? buffer->buffer : VK_NULL_HANDLE, createInfo.memorySize);
        }

        outBuffer = std::move(buffer);
        return DeviceResult::Success;
    }

    /* --- POLLING METHODS --- */

    bool VulkanBuffer::Flush(const u64 offset, const u64 givenMemorySize)
    {
        if (!Buffer::Flush(offset, givenMemorySize))
            return false;

        const VkResult result = vmaFlushAllocation(device->GetVulkanMemoryAllocator(), allocation, offset, givenMemorySize);
        return result == VK_SUCCESS;
    }

    bool VulkanBuffer::Invalidate(const u64 offset, const u64 givenMemorySize)
    {
        if (!Buffer::Invalidate(offset, givenMemorySize))
            return false;

        const VkResult result = vmaInvalidateAllocation(device->GetVulkanMemoryAllocator(), allocation, offset, givenMemorySize);
        return result == VK_SUCCESS;
    }

    /* --- DESTRUCTOR --- */

    VulkanBuffer::~VulkanBuffer()
    {
        if (resourceID.has_value()) device->GetResourceTable().RemoveBuffer(*resourceID);

        if (mappedMemory != nullptr) vmaUnmapMemory(device->GetVulkanMemoryAllocator(), allocation);
        vmaDestroyBuffer(device->GetVulkanMemoryAllocator(), buffer, allocation);
    }

}