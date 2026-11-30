//
// Created by Nikolay Kanchevski on 5.12.23.
//

#pragma once

#include "RenderingResource.h"
#include "ResourceID.h"

namespace Sierra
{

    enum class BufferUsage : uint8
    {
        Undefined             = 0x0000,
        SourceMemory          = 0x0001,
        DestinationMemory     = 0x0002,
        Uniform               = 0x0004,
        Storage               = 0x0008,
        Index                 = 0x0010,
        Vertex                = 0x0020
    };
    SR_DEFINE_ENUM_FLAG_OPERATORS(BufferUsage);

    enum class BufferMemoryLocation : bool
    {
        RAM,
        VRAM
    };

    struct BufferCreateInfo
    {
        std::string_view name = "Buffer";
        uint64 memorySize = 0;
        BufferUsage usage = BufferUsage::Undefined;
        BufferMemoryLocation memoryLocation = BufferMemoryLocation::VRAM;
    };

    struct UniformBufferID final : ResourceID { };
    struct StorageBufferID final : ResourceID { };

    struct BufferMemoryRange
    {
        uint64 offset = 0;
        uint64 memorySize = 0;
    };

    class SIERRA_API Buffer : public virtual RenderingResource
    {
    public:
        /* --- POLLING METHODS --- */
        virtual bool Flush(uint64 offset, uint64 memorySize);

        bool Write(uint64 offset, std::span<const uint8> buffer);
        bool Read(uint64 offset, uint64 memorySize, std::span<const uint8>& outBuffer);

        template<typename T>
        bool WriteAs(const uint64 offset, const T& value)
        {
            return Write(offset, { reinterpret_cast<const uint8*>(&value), sizeof(T) });
        }

        template<typename T>
        bool ReadAs(const uint64 offset, T*& outValue)
        {
            std::span<const uint8> buffer = { };
            const bool result = Read(offset, sizeof(T), buffer);

            outValue = reinterpret_cast<T*>(buffer.data());
            return result;
        }

        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual uint64 GetMemorySize() const noexcept = 0;
        [[nodiscard]] virtual void* GetMappedMemory() const noexcept = 0;

        template<typename T>
        [[nodiscard]] T* GetMappedMemoryAs() const
        {
            if (sizeof(T) > GetMemorySize())
                return nullptr;

            return reinterpret_cast<T*>(GetMappedMemory());
        }

        [[nodiscard]] virtual UniformBufferID GetUniformID() const noexcept = 0;
        [[nodiscard]] virtual StorageBufferID GetStorageID() const noexcept = 0;

        /* --- COPY SEMANTICS --- */
        Buffer(const Buffer&) = delete;
        Buffer& operator=(const Buffer&) = delete;

        /* --- MOVE SEMANTICS --- */
        Buffer(Buffer&&) noexcept = default;
        Buffer& operator=(Buffer&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~Buffer() noexcept override = default;

    protected:
        /* --- CONSTRUCTORS --- */
        explicit Buffer(const BufferCreateInfo& createInfo);

    };

}
