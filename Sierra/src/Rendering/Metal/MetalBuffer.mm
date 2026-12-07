//
// Created by Nikolay Kanchevski on 5.12.23.
//

#include "MetalBuffer.h"

#include "../DeviceErrors.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    MTLResourceOptions BufferMemoryLocationToResourceOptions(const BufferMemoryLocation memoryLocation) noexcept
    {
        switch (memoryLocation)
        {
            case BufferMemoryLocation::RAM:      return MTLResourceStorageModeShared | MTLResourceHazardTrackingModeUntracked | MTLResourceCPUCacheModeDefaultCache;
            case BufferMemoryLocation::VRAM:      return MTLResourceStorageModePrivate | MTLResourceHazardTrackingModeUntracked | MTLResourceCPUCacheModeWriteCombined;
        }

        return MTLResourceStorageModeShared | MTLResourceHazardTrackingModeUntracked | MTLResourceCPUCacheModeDefaultCache;
    }

    /* --- CONSTRUCTORS --- */

    MetalBuffer::MetalBuffer(const MetalDevice& device, const BufferCreateInfo& createInfo)
        : MetalResource(createInfo.name), Buffer(createInfo), device(&device)
    {
        SR_THROW_IF(createInfo.usage & BufferUsage::Uniform && createInfo.memorySize > device.GetLimits().maxUniformBufferMemorySize, ValueOutOfRangeError(SR_FORMAT("Cannot create buffer [{0}], as specified memory size is greater than device [{1}]'s max uniform buffer size - use Device::GetLimits() to query limits", createInfo.name, device.GetName()), createInfo.memorySize, static_cast<uint64>(0), device.GetLimits().maxUniformBufferMemorySize));
        SR_THROW_IF(createInfo.usage & BufferUsage::Storage && createInfo.memorySize > device.GetLimits().maxStorageBufferMemorySize, ValueOutOfRangeError(SR_FORMAT("Cannot create buffer [{0}], as specified memory size is greater than device [{1}]'s max storage buffer size - use Device::GetLimits() to query limits", createInfo.name, device.GetName()), createInfo.memorySize, static_cast<uint64>(0), device.GetLimits().maxUniformBufferMemorySize));

        // Create buffer
        buffer = [device.GetMetalDevice() newBufferWithLength: createInfo.memorySize options: BufferMemoryLocationToResourceOptions(createInfo.memoryLocation)];
        SR_THROW_IF(buffer == nil, UnknownDeviceError(SR_FORMAT("Could not create buffer [{0}]", createInfo.name)));
        device.SetResourceName(buffer, createInfo.name);

        // Map and reset memory if CPU-visible
        if (createInfo.memoryLocation == BufferMemoryLocation::RAM) std::memset([buffer contents], 0, createInfo.memorySize);

        // Make buffer accessible from shaders, for whichever of its usages they can access it with
        if (createInfo.usage & BufferUsage::Uniform) uniformBufferID = device.GetResourceTable().AddUniformBuffer(buffer);
        if (createInfo.usage & BufferUsage::Storage) storageBufferID = device.GetResourceTable().AddStorageBuffer(buffer);
    }

    /* --- POLLING METHODS --- */

    bool MetalBuffer::Flush(const uint64 offset, const uint64 memorySize)
    {
        if (!Buffer::Flush(offset, memorySize))
            return false;

        // NOTE: Metal does not have a Flush functionality
        return true;
    }

    /* --- GETTER METHODS --- */

    std::string_view MetalBuffer::GetName() const noexcept
    {
        return { buffer.label.UTF8String, buffer.label.length };
    }

    uint64 MetalBuffer::GetMemorySize() const noexcept
    {
        return buffer.length;
    }

    void* MetalBuffer::GetMappedMemory() const noexcept
    {
        return buffer.contents;
    }

    /* --- DESTRUCTOR --- */

    MetalBuffer::~MetalBuffer() noexcept
    {
        // NOTE: Buffers are only destroyed once the GPU is done with them (see DestructionScheduler), so their slots can be reused right away
        if (uniformBufferID.has_value()) device->GetResourceTable().RemoveUniformBuffer(*uniformBufferID);
        if (storageBufferID.has_value()) device->GetResourceTable().RemoveStorageBuffer(*storageBufferID);

        [buffer release];
    }

}
