//
// Created by Nikolay Kanchevski on 22.12.26.
//

#include "ArenaBuffer.h"

namespace SierraEngine
{

    namespace
    {
        constexpr u64 BUFFER_GROWTH_FACTOR = 2;
    }

    /* --- CONSTRUCTORS --- */

    ArenaBuffer::ArenaBuffer(const ArenaBufferCreateInfo& createInfo)
        : device(&createInfo.device), destructionScheduler(&createInfo.destructionScheduler), usage(createInfo.usage | Sierra::BufferUsage::SourceMemory)
    {
        APP_THROW_IF(createInfo.initialMemorySize == 0, Sierra::InvalidValueError(SR_FORMAT("Cannot create arena buffer [{0}], as specified initial memory size must be greater than [0]", createInfo.name)));
        APP_THROW_IF(createInfo.usage == Sierra::BufferUsage::Undefined, Sierra::InvalidValueError(SR_FORMAT("Cannot create arena buffer [{0}], as specified usage must not be [Sierra::BufferUsage::Undefined]", createInfo.name)));

        const Sierra::BufferCreateInfo bufferCreateInfo
        {
            .name = createInfo.name,
            .memorySize = createInfo.initialMemorySize,
            .usage = usage,
            .memoryLocation = Sierra::BufferMemoryLocation::Host
        };
        APP_THROW_IF(device->CreateBuffer(bufferCreateInfo, buffer) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError(SR_FORMAT("Could not create arena buffer [{0}]", createInfo.name)));
    }

    /* --- POLLING METHODS --- */

    void ArenaBuffer::Reset()
    {
        currentOffset = 0;
    }

    u64 ArenaBuffer::Write(const std::span<const u8> memory, const u64 alignment)
    {
        // Sizes of types are rarely powers of two, so offset cannot be aligned with a bit mask
        const u64 offset = (currentOffset + alignment - 1) / alignment * alignment;
        const u64 endOffset = offset + memory.size();

        if (endOffset > buffer->GetMemorySize()) Grow(endOffset);
        APP_THROW_IF(!buffer->Write(offset, memory), Sierra::InvalidOperationError(SR_FORMAT("Could not write to arena buffer [{0}]", buffer->GetName())));

        currentOffset = endOffset;
        return offset;
    }

    /* --- MOVE SEMANTICS --- */

    ArenaBuffer& ArenaBuffer::operator=(ArenaBuffer&& other) noexcept
    {
        // Replaced buffer is left to the other arena, whose destructor queues it for destruction
        std::swap(device, other.device);
        std::swap(destructionScheduler, other.destructionScheduler);
        std::swap(usage, other.usage);
        std::swap(currentOffset, other.currentOffset);
        std::swap(buffer, other.buffer);
        return *this;
    }

    /* --- DESTRUCTOR --- */

    ArenaBuffer::~ArenaBuffer()
    {
        destructionScheduler->QueueResource(std::move(buffer));
    }

    /* --- PRIVATE METHODS --- */

    void ArenaBuffer::Grow(const u64 requiredMemorySize)
    {
        const Sierra::BufferCreateInfo bufferCreateInfo
        {
            .name = buffer->GetName(),
            .memorySize = glm::max(requiredMemorySize, buffer->GetMemorySize() * BUFFER_GROWTH_FACTOR),
            .usage = usage,
            .memoryLocation = Sierra::BufferMemoryLocation::Host
        };

        std::unique_ptr<Sierra::Buffer> grownBuffer = nullptr;
        APP_THROW_IF(device->CreateBuffer(bufferCreateInfo, grownBuffer) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError(SR_FORMAT("Could not grow arena buffer [{0}] to fit [{1}] bytes", buffer->GetName(), requiredMemorySize)));

        // Keep what has been written so far at the same offsets, so indices already returned stay valid
        APP_THROW_IF(!grownBuffer->Write(0, { static_cast<const u8*>(buffer->GetMappedMemory()), currentOffset }), Sierra::InvalidOperationError(SR_FORMAT("Could not copy memory of arena buffer [{0}] over to its grown one", buffer->GetName())));

        // Replace old buffer, once frames reading from it are done
        destructionScheduler->QueueResource(std::move(buffer));
        buffer = std::move(grownBuffer);
    }

}
