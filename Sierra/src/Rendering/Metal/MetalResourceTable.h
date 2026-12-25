//
// Created by Nikolay Kanchevski on 16.03.24.
//

#pragma once

#if !defined(__OBJC__)
    namespace Sierra
    {
        using MTLBuffer = void;
        using MTLTexture = void;
        using MTLSamplerState = void;
        using MTLArgumentEncoder = void;
        using MTLRenderCommandEncoder = void;
        using MTLComputeCommandEncoder = void;
    }
#endif

#include "MetalResource.h"

#include "../DeviceResourceID.h"
#include "../../Core/HandleManager.hpp"
#include "../../../include/Sierra/Sierra.slang"

namespace Sierra
{

    class MetalDevice;

    class SIERRA_API MetalResourceTable final
    {
    public:
        /* --- POLLING METHODS --- */
        // NOTE: A buffer or image takes a single slot, at which each of its given views (nil for ones shaders cannot access it as) is registered in its array, so whichever way shaders access it, its ID is the same
        [[nodiscard]] BufferID AddBuffer(id<MTLBuffer> uniformBuffer, id<MTLBuffer> storageBuffer);
        [[nodiscard]] ImageID AddImage(id<MTLTexture> sampledTexture, id<MTLTexture> storageTexture);
        [[nodiscard]] SamplerID AddSampler(id<MTLSamplerState> samplerState);

        void RemoveBuffer(BufferID ID);
        void RemoveImage(ImageID ID);
        void RemoveSampler(SamplerID ID);

        // Binds the argument buffer, and makes every resource within it resident, for the duration of the encoder
        void BindToRenderEncoder(id<MTLRenderCommandEncoder> renderEncoder) const;
        void BindToComputeEncoder(id<MTLComputeCommandEncoder> computeEncoder) const;

        /* --- CONSTANTS --- */
        constexpr static u32 BINDLESS_ARGUMENT_BUFFER_INDEX                        = 0;
        constexpr static u32 BINDLESS_ARGUMENT_BUFFER_UNIFORM_BUFFER_INDEX         = 0;
        constexpr static u32 BINDLESS_ARGUMENT_BUFFER_STORAGE_BUFFER_INDEX         = 1;
        constexpr static u32 BINDLESS_ARGUMENT_BUFFER_SAMPLED_IMAGE_INDEX          = 2;
        constexpr static u32 BINDLESS_ARGUMENT_BUFFER_STORAGE_IMAGE_INDEX          = 3;
        constexpr static u32 BINDLESS_ARGUMENT_BUFFER_SAMPLER_INDEX                = 4;

        constexpr static u32 PUSH_CONSTANT_INDEX = 1;
        constexpr static u32 VERTEX_BUFFER_INDEX = 30;

        constexpr static u32 UNIFORM_BUFFER_CAPACITY         = 8192;
        constexpr static u32 STORAGE_BUFFER_CAPACITY         = 8192;
        constexpr static u32 SAMPLED_IMAGE_CAPACITY          = 8192;
        constexpr static u32 STORAGE_IMAGE_CAPACITY          = 8192;
        constexpr static u32 SAMPLER_CAPACITY                = 1024;

    private:
        friend class MetalDevice;
        friend class MetalInstance;

        /* --- CONSTRUCTORS --- */
        MetalResourceTable() = default;

        constexpr static u32 UNIFORM_BUFFER_INDEX        = 0;
        constexpr static u32 STORAGE_BUFFER_INDEX        = UNIFORM_BUFFER_INDEX + UNIFORM_BUFFER_CAPACITY;
        constexpr static u32 SAMPLED_IMAGE_INDEX         = STORAGE_BUFFER_INDEX + STORAGE_BUFFER_CAPACITY;
        constexpr static u32 STORAGE_IMAGE_INDEX         = SAMPLED_IMAGE_INDEX + SAMPLED_IMAGE_CAPACITY;
        constexpr static u32 SAMPLER_INDEX               = STORAGE_IMAGE_INDEX + STORAGE_IMAGE_CAPACITY;

        const MetalDevice* device = nullptr;

        id<MTLArgumentEncoder> argumentEncoder = nil;
        id<MTLBuffer> argumentBuffer = nil;

        struct BufferSlot
        {
            id<MTLBuffer> uniformBuffer = nil;
            id<MTLBuffer> storageBuffer = nil;
        };

        struct ImageSlot
        {
            id<MTLTexture> sampledTexture = nil;
            id<MTLTexture> storageTexture = nil;
        };

        mutable std::mutex mutex = { }; // Guards the encoder and the handle managers, as resources may be created and destroyed (and command buffers be encoded) from any thread
        HandleManager<BufferID, BufferSlot> buffers = { };
        HandleManager<ImageID, ImageSlot> images = { };
        HandleManager<SamplerID> samplers = { }; // NOTE: Sampler states are not resources, so they need not be made resident

    };

}
