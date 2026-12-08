//
// Created by Nikolay Kanchevski on 5.12.23.
//

#include "Buffer.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    Buffer::Buffer(const BufferCreateInfo& createInfo)
    {
        SR_THROW_IF(createInfo.name.empty(), InvalidValueError("Cannot create buffer, as specified name must not be empty"));
        SR_THROW_IF(createInfo.memorySize == 0, InvalidValueError(SR_FORMAT("Memory size of buffer [{0}] must not be equal to [0]", createInfo.name)));
        SR_THROW_IF(createInfo.usage == BufferUsage::Undefined, InvalidValueError(SR_FORMAT("Usage of buffer [{0}] must not be [BufferUsage::Undefined]", createInfo.name)));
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

        std::memcpy(static_cast<u8*>(GetMappedMemory()) + offset, buffer.data(), buffer.size());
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


}