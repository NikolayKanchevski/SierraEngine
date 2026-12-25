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
        [[nodiscard]] BufferUsage GetUsage() const override { return usage; }
        [[nodiscard]] void* GetMappedMemory() const override;

        [[nodiscard]] id<MTLBuffer> GetMetalBuffer() const { return buffer; }

        /* --- DESTRUCTOR --- */
        ~MetalBuffer() override;

    protected:
        /* --- GETTER METHODS --- */
        [[nodiscard]] std::optional<BufferID> GetResourceID() const override { return resourceID; }

    private:
        friend class MetalDevice;

        /* --- CONSTRUCTORS --- */
        MetalBuffer() = default;

        /* --- PROPERTIES --- */
        const MetalDevice* device = nullptr;
        id<MTLBuffer> buffer = nil;
        BufferUsage usage = BufferUsage::Undefined;

        std::optional<BufferID> resourceID = std::nullopt;

    };

}
