//
// Created by Nikolay Kanchevski on 5.12.23.
//

#include "Buffer.h"

#include "Device.h"

namespace Sierra
{

    /* --- FACTORY --- */

    DeviceResult Device::CreateBuffer(const BufferCreateInfo& createInfo, std::unique_ptr<Buffer>&) const
    {
        if (createInfo.memorySize == 0)
        {
            SR_ERROR("Cannot create buffer [{0}], as its memory size must not be [0]", createInfo.name);
            return DeviceResult::InvalidCreateInfo;
        }

        if (createInfo.usage == BufferUsage::Undefined)
        {
            SR_ERROR("Cannot create buffer [{0}], as its usage must not be [BufferUsage::Undefined]", createInfo.name);
            return DeviceResult::InvalidCreateInfo;
        }

        const DeviceLimits limits = GetLimits();
        if (createInfo.usage & BufferUsage::Uniform && createInfo.memorySize > limits.maxUniformBufferMemorySize)
        {
            SR_ERROR("Cannot create buffer [{0}], as its memory size of [{1}] exceeds the max uniform buffer size of [{2}] of device [{3}]", createInfo.name, createInfo.memorySize, limits.maxUniformBufferMemorySize, GetName());
            return DeviceResult::LimitExceeded;
        }

        if (createInfo.usage & BufferUsage::Storage && createInfo.memorySize > limits.maxStorageBufferMemorySize)
        {
            SR_ERROR("Cannot create buffer [{0}], as its memory size of [{1}] exceeds the max storage buffer size of [{2}] of device [{3}]", createInfo.name, createInfo.memorySize, limits.maxStorageBufferMemorySize, GetName());
            return DeviceResult::LimitExceeded;
        }

        return DeviceResult::Success;
    }

    /* --- POLLING METHODS --- */

    bool Buffer::Flush(const u64 offset, const u64 memorySize)
    {
        if (GetMappedMemory() == nullptr || (offset + memorySize > GetMemorySize()))
            return false;

        return true;
    }

    bool Buffer::Invalidate(const u64 offset, const u64 memorySize)
    {
        if (GetMappedMemory() == nullptr || (offset + memorySize > GetMemorySize()))
            return false;

        return true;
    }

    bool Buffer::Write(const u64 offset, const std::span<const u8> buffer)
    {
        if (GetMappedMemory() == nullptr || offset + buffer.size() > GetMemorySize())
            return false;

        std::ranges::copy(buffer, static_cast<u8*>(GetMappedMemory()) + offset);
        return Flush(offset, buffer.size());
    }

    bool Buffer::Read(const u64 offset, const u64 memorySize, std::span<const u8>& outBuffer)
    {
        if (GetMappedMemory() == nullptr || offset + memorySize > GetMemorySize())
            return false;

        // Discard stale cached memory, so what the device wrote is seen
        if (!Invalidate(offset, memorySize))
            return false;

        outBuffer = { static_cast<const u8*>(GetMappedMemory()) + offset, memorySize };
        return true;
    }

    /* --- OPERATORS --- */

    Buffer::operator ShaderUniformBuffer() const
    {
        const std::optional<BufferID> resourceID = GetResourceID();
        if (!resourceID.has_value() || !(GetUsage() & BufferUsage::Uniform))
        {
            SR_WARNING("Cannot bind buffer [{0}] to shaders as a uniform buffer, as its usage does not feature [BufferUsage::Uniform]", GetName());
            return NULL_UNIFORM_BUFFER;
        }

        return ShaderUniformBuffer(std::to_underlying(*resourceID));
    }

    Buffer::operator ShaderStorageBuffer() const
    {
        const std::optional<BufferID> resourceID = GetResourceID();
        if (!resourceID.has_value() || !(GetUsage() & BufferUsage::Storage))
        {
            SR_WARNING("Cannot bind buffer [{0}] to shaders as a storage buffer, as its usage does not feature [BufferUsage::Storage]", GetName());
            return NULL_STORAGE_BUFFER;
        }

        return ShaderStorageBuffer(std::to_underlying(*resourceID));
    }

}