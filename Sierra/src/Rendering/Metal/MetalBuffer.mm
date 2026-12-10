//
// Created by Nikolay Kanchevski on 5.12.23.
//

#include "MetalBuffer.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    MTLResourceOptions BufferMemoryLocationToResourceOptions(const BufferMemoryLocation memoryLocation)
    {
        switch (memoryLocation)
        {
            case BufferMemoryLocation::Host:      return MTLResourceStorageModeShared | MTLResourceHazardTrackingModeUntracked | MTLResourceCPUCacheModeDefaultCache;
            case BufferMemoryLocation::Device:      return MTLResourceStorageModePrivate | MTLResourceHazardTrackingModeUntracked | MTLResourceCPUCacheModeWriteCombined;
        }

        std::unreachable();
    }

    /* --- CONSTRUCTORS --- */

    DeviceResult MetalDevice::CreateBuffer(const BufferCreateInfo& createInfo, std::unique_ptr<Buffer>& outBuffer) const
    {
        if (const DeviceResult result = Device::CreateBuffer(createInfo, outBuffer); result != DeviceResult::Success)
            return result;

        std::unique_ptr<MetalBuffer> buffer(new MetalBuffer());
        buffer->name = createInfo.name;
        buffer->device = this;

        // Create buffer
        buffer->buffer = [GetMetalDevice() newBufferWithLength: createInfo.memorySize options: BufferMemoryLocationToResourceOptions(createInfo.memoryLocation)];
        if (buffer->buffer == nil)
        {
            SR_ERROR("Could not create buffer [{0}] on device [{1}]", createInfo.name, GetName());
            return DeviceResult::InsufficientVRAM;
        }
        SetResourceName(buffer->buffer, createInfo.name);

        // Reset memory if CPU-visible
        if (createInfo.memoryLocation == BufferMemoryLocation::Host) std::memset([buffer->buffer contents], 0, createInfo.memorySize);

        // Make buffer accessible from shaders, for whichever of its usages they can access it with
        if (createInfo.usage & BufferUsage::Uniform) buffer->uniformBufferID = GetResourceTable().AddUniformBuffer(buffer->buffer);
        if (createInfo.usage & BufferUsage::Storage) buffer->storageBufferID = GetResourceTable().AddStorageBuffer(buffer->buffer);

        outBuffer = std::move(buffer);
        return DeviceResult::Success;
    }

    /* --- POLLING METHODS --- */

    bool MetalBuffer::Flush(const u64 offset, const u64 memorySize)
    {
        if (!Buffer::Flush(offset, memorySize))
            return false;

        // NOTE: Metal does not have a Flush functionality
        return true;
    }

    /* --- GETTER METHODS --- */

    std::string_view MetalBuffer::GetName() const
    {
        return { buffer.label.UTF8String, buffer.label.length };
    }

    u64 MetalBuffer::GetMemorySize() const
    {
        return buffer.length;
    }

    void* MetalBuffer::GetMappedMemory() const
    {
        return buffer.contents;
    }

    /* --- DESTRUCTOR --- */

    MetalBuffer::~MetalBuffer()
    {
        // NOTE: Buffers are only destroyed once the GPU is done with them (see DestructionScheduler), so their slots can be reused right away
        if (uniformBufferID.has_value()) device->GetResourceTable().RemoveUniformBuffer(*uniformBufferID);
        if (storageBufferID.has_value()) device->GetResourceTable().RemoveStorageBuffer(*storageBufferID);

        [buffer release];
    }

}
