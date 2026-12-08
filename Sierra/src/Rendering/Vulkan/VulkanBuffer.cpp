//
// Created by Nikolay Kanchevski on 5.12.23.
//

#include "VulkanBuffer.h"

#include "VulkanErrorHandler.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    VkBufferUsageFlags BufferUsageToVkBufferUsageFlags(const BufferUsage bufferType) noexcept
    {
        VkBufferUsageFlags usageFlags = 0;
        if (bufferType & BufferUsage::SourceMemory)              usageFlags |= VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        if (bufferType & BufferUsage::DestinationMemory)         usageFlags |= VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        if (bufferType & BufferUsage::Uniform)                   usageFlags |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
        if (bufferType & BufferUsage::Storage)                   usageFlags |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
        if (bufferType & BufferUsage::Index)                     usageFlags |= VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
        if (bufferType & BufferUsage::Vertex)                    usageFlags |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
        return usageFlags;
    }

    VmaMemoryUsage BufferMemoryLocationToVmaMemoryUsage(const BufferMemoryLocation memoryLocation) noexcept
    {
        switch (memoryLocation)
        {
            case BufferMemoryLocation::Host:       return VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
            case BufferMemoryLocation::Device:      return VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
            default:                              break;
        }

        return VMA_MEMORY_USAGE_AUTO;
    }

    /* --- CONSTRUCTORS --- */

    VulkanBuffer::VulkanBuffer(const VulkanDevice& givenDevice, const BufferCreateInfo& createInfo)
        : Buffer(createInfo), VulkanResource(createInfo.name), device(&givenDevice), memorySize(createInfo.memorySize)
    {
        SR_THROW_IF(createInfo.usage & BufferUsage::Uniform && createInfo.memorySize > device->GetLimits().maxUniformBufferMemorySize, ValueOutOfRangeError(SR_FORMAT("Cannot create buffer [{0}], as specified memory size is greater than device [{1}]'s max uniform buffer size - use Device::GetLimits() to query limits", createInfo.name, device->GetName()), createInfo.memorySize, static_cast<uint64>(0), device->GetLimits().maxUniformBufferMemorySize));
        SR_THROW_IF(createInfo.usage & BufferUsage::Storage && createInfo.memorySize > device->GetLimits().maxStorageBufferMemorySize, ValueOutOfRangeError(SR_FORMAT("Cannot create buffer [{0}], as specified memory size is greater than device [{1}]'s max storage buffer size - use Device::GetLimits() to query limits", createInfo.name, device->GetName()), createInfo.memorySize, static_cast<uint64>(0), device->GetLimits().maxStorageBufferMemorySize));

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
            .memoryTypeBits = std::numeric_limits<uint32>::max(),
            .priority = 0.5f
        };

        // Create and allocate buffer
        const VkResult result = vmaCreateBuffer(device->GetVulkanMemoryAllocator(), &bufferCreateInfo, &allocationCreateInfo, &buffer, &allocation, nullptr);
        if (result != VK_SUCCESS) HandleVulkanError(result, SR_FORMAT("Could not create buffer [{0}]", createInfo.name));
        device->SetResourceName(buffer, VK_OBJECT_TYPE_BUFFER, createInfo.name);

        // Map and reset memory if CPU-visible, flushing reset, so it is not written back over what device later writes to non-coherent memory
        if (createInfo.memoryLocation == BufferMemoryLocation::Host)
        {
            vmaMapMemory(device->GetVulkanMemoryAllocator(), allocation, &mappedMemory);
            std::memset(mappedMemory, 0, createInfo.memorySize);
            vmaFlushAllocation(device->GetVulkanMemoryAllocator(), allocation, 0, VK_WHOLE_SIZE);
        }

        // Make buffer accessible from shaders, for whichever of its usages they can access it with
        if (createInfo.usage & BufferUsage::Uniform) uniformID = device->GetResourceTable().AddUniformBuffer(buffer, createInfo.memorySize);
        if (createInfo.usage & BufferUsage::Storage) storageID = device->GetResourceTable().AddStorageBuffer(buffer, createInfo.memorySize);
    }

    /* --- POLLING METHODS --- */

    bool VulkanBuffer::Flush(const uint64 offset, const uint64 givenMemorySize)
    {
        if (!Buffer::Flush(offset, givenMemorySize))
            return false;

        const VkResult result = vmaFlushAllocation(device->GetVulkanMemoryAllocator(), allocation, offset, givenMemorySize);
        return result == VK_SUCCESS;
    }

    bool VulkanBuffer::Invalidate(const uint64 offset, const uint64 givenMemorySize)
    {
        if (!Buffer::Invalidate(offset, givenMemorySize))
            return false;

        const VkResult result = vmaInvalidateAllocation(device->GetVulkanMemoryAllocator(), allocation, offset, givenMemorySize);
        return result == VK_SUCCESS;
    }

    /* --- DESTRUCTOR --- */

    VulkanBuffer::~VulkanBuffer() noexcept
    {
        if (uniformID.has_value()) device->GetResourceTable().RemoveUniformBuffer(*uniformID);
        if (storageID.has_value()) device->GetResourceTable().RemoveStorageBuffer(*storageID);

        if (mappedMemory != nullptr) vmaUnmapMemory(device->GetVulkanMemoryAllocator(), allocation);
        vmaDestroyBuffer(device->GetVulkanMemoryAllocator(), buffer, allocation);
    }

}