//
// Created by Nikolay Kanchevski on 5.12.23.
//

#pragma once

#if !defined(__OBJC__)
    namespace Sierra
    {
        using MTLBuffer = void;
        using MTLResourceOptions = ulong;
    }
#endif

#include "../Buffer.h"
#include "MetalResource.h"

#include "MetalDevice.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API MTLResourceOptions BufferMemoryLocationToResourceOptions(BufferMemoryLocation memoryLocation) noexcept;

    class SIERRA_API MetalBuffer final : public Buffer, public MetalResource
    {
    public:
        /* --- CONSTRUCTORS --- */
        MetalBuffer(const MetalDevice& device, const BufferCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        bool Flush(uint64 offset, uint64 memorySize) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::string_view GetName() const noexcept override;

        [[nodiscard]] uint64 GetMemorySize() const noexcept override;
        [[nodiscard]] void* GetMappedMemory() const noexcept override;

        [[nodiscard]] std::optional<UniformBufferID> GetUniformID() const noexcept override { return uniformBufferID; }
        [[nodiscard]] std::optional<StorageBufferID> GetStorageID() const noexcept override { return storageBufferID; }

        [[nodiscard]] id<MTLBuffer> GetMetalBuffer() const noexcept { return buffer; }

        /* --- COPY SEMANTICS --- */
        MetalBuffer(const MetalBuffer&) = delete;
        MetalBuffer& operator=(const MetalBuffer&) = delete;

        /* --- MOVE SEMANTICS --- */
        MetalBuffer(MetalBuffer&&) noexcept = default;
        MetalBuffer& operator=(MetalBuffer&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~MetalBuffer() noexcept override;

    private:
        const MetalDevice* device = nullptr;
        id<MTLBuffer> buffer = nil;

        std::optional<UniformBufferID> uniformBufferID = std::nullopt;
        std::optional<StorageBufferID> storageBufferID = std::nullopt;

    };

}
