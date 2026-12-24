//
// Created by Nikolay Kanchevski on 22.12.26.
//

#pragma once

#include <Sierra/src/Rendering/Device.h>

#include "../../Core/API.h"

namespace SierraEngine
{

    struct ArenaBufferCreateInfo
    {
        std::string_view name = "Arena Buffer";

        size initialMemorySize = 0;
        Sierra::BufferUsage usage = Sierra::BufferUsage::Undefined;

        const Sierra::Device& device;
        Sierra::DestructionScheduler& destructionScheduler;
    };

    class SIERRA_ENGINE_API ArenaBuffer final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit ArenaBuffer(const ArenaBufferCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Reset();

        // NOTE: Writing may grow the arena, which replaces its buffer (and its ID), so get those only once everything has been written
        u64 Write(std::span<const u8> memory, u64 alignment = 1);

        // Values are placed at multiples of their size, so the index returned is the one to read them at, when the whole buffer is seen as an array of their type
        template<Sierra::ShaderDataType T>
        u32 WriteAs(const T& value)
        {
            return WriteArrayAs<T>({ &value, 1 });
        }

        template<Sierra::ShaderDataType T>
        u32 WriteArrayAs(const std::span<const T> values)
        {
            return static_cast<u32>(Write({ reinterpret_cast<const u8*>(values.data()), values.size_bytes() }, sizeof(T)) / sizeof(T));
        }

        /* --- GETTER METHODS --- */
        [[nodiscard]] Sierra::StorageBufferID GetStorageID() const noexcept { return *buffer->GetStorageID(); }
        [[nodiscard]] const Sierra::Buffer& GetBuffer() const noexcept { return *buffer; }

        /* --- COPY SEMANTICS --- */
        ArenaBuffer(const ArenaBuffer&) = delete;
        ArenaBuffer& operator=(const ArenaBuffer&) = delete;

        /* --- MOVE SEMANTICS --- */
        ArenaBuffer(ArenaBuffer&&) noexcept = default;
        ArenaBuffer& operator=(ArenaBuffer&& other) noexcept;

        /* --- DESTRUCTOR --- */
        ~ArenaBuffer();

    private:
        const Sierra::Device* device = nullptr;
        Sierra::DestructionScheduler* destructionScheduler = nullptr;

        Sierra::BufferUsage usage = Sierra::BufferUsage::Undefined;

        u64 currentOffset = 0;
        std::unique_ptr<Sierra::Buffer> buffer = nullptr;

        void Grow(u64 requiredMemorySize);

    };

}