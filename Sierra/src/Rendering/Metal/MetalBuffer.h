//
// Created by Nikolay Kanchevski on 5.12.23.
//

#pragma once

#if !defined(__OBJC__)
    namespace Sierra
    {
        using MTLBuffer = void;
        using MTLResourceOptions = unsigned long;
    }
#endif

#include "../Buffer.h"
#include "MetalResource.h"

#include "MetalDevice.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API MTLResourceOptions BufferMemoryLocationToResourceOptions(BufferMemoryLocation memoryLocation);

    class SIERRA_API MetalBuffer final : public Buffer, public MetalResource
    {
    public:
        /* --- POLLING METHODS --- */
        bool Flush(u64 offset, u64 memorySize) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::string_view GetName() const override;

        [[nodiscard]] u64 GetMemorySize() const override;
        [[nodiscard]] void* GetMappedMemory() const override;

        [[nodiscard]] std::optional<UniformBufferID> GetUniformID() const override { return uniformBufferID; }
        [[nodiscard]] std::optional<StorageBufferID> GetStorageID() const override { return storageBufferID; }

        [[nodiscard]] id<MTLBuffer> GetMetalBuffer() const { return buffer; }

        /* --- DESTRUCTOR --- */
        ~MetalBuffer() override;

    private:
        friend class MetalDevice;

        /* --- CONSTRUCTORS --- */
        MetalBuffer() = default;

        /* --- PROPERTIES --- */
        const MetalDevice* device = nullptr;
        id<MTLBuffer> buffer = nil;

        std::optional<UniformBufferID> uniformBufferID = std::nullopt;
        std::optional<StorageBufferID> storageBufferID = std::nullopt;

    };

}
