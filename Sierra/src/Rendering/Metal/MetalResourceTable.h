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
#include "../ResourceID.h"
#include "../../Core/HandleManager.hpp"

#import "../Buffer.h"
#import "../Image.h"
#import "../Sampler.h"

namespace Sierra
{

    class MetalDevice;

    // Bindless argument buffer of a device, which resources accessible from shaders write themselves to once created, and remove themselves from once destroyed (see ResourceID.h)
    class SIERRA_API MetalResourceTable final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit MetalResourceTable(const MetalDevice& device);

        /* --- POLLING METHODS --- */
        [[nodiscard]] UniformBufferID AddUniformBuffer(id<MTLBuffer> buffer);
        [[nodiscard]] StorageBufferID AddStorageBuffer(id<MTLBuffer> buffer);
        [[nodiscard]] SampledImageID AddSampledImage(id<MTLTexture> texture);
        [[nodiscard]] StorageImageID AddStorageImage(id<MTLTexture> texture);
        [[nodiscard]] SamplerID AddSampler(id<MTLSamplerState> samplerState);

        void RemoveUniformBuffer(UniformBufferID ID) noexcept;
        void RemoveStorageBuffer(StorageBufferID ID) noexcept;
        void RemoveSampledImage(SampledImageID ID) noexcept;
        void RemoveStorageImage(StorageImageID ID) noexcept;
        void RemoveSampler(SamplerID ID) noexcept;

        // Binds the argument buffer, and makes every resource within it resident, for the duration of the encoder
        void BindToRenderEncoder(id<MTLRenderCommandEncoder> renderEncoder) const;
        void BindToComputeEncoder(id<MTLComputeCommandEncoder> computeEncoder) const;

        /* --- CONSTANTS --- */
        constexpr static uint32 BINDLESS_ARGUMENT_BUFFER_INDEX                        = 0;
        constexpr static uint32 BINDLESS_ARGUMENT_BUFFER_UNIFORM_BUFFER_INDEX         = 0;
        constexpr static uint32 BINDLESS_ARGUMENT_BUFFER_STORAGE_BUFFER_INDEX         = 1;
        constexpr static uint32 BINDLESS_ARGUMENT_BUFFER_SAMPLED_IMAGE_INDEX          = 2;
        constexpr static uint32 BINDLESS_ARGUMENT_BUFFER_STORAGE_IMAGE_INDEX          = 3;
        constexpr static uint32 BINDLESS_ARGUMENT_BUFFER_SAMPLER_INDEX                = 4;

        constexpr static uint32 PUSH_CONSTANT_INDEX = 1;
        constexpr static uint32 VERTEX_BUFFER_INDEX = 30;

        constexpr static uint32 UNIFORM_BUFFER_CAPACITY         = 8192;
        constexpr static uint32 STORAGE_BUFFER_CAPACITY         = 8192;
        constexpr static uint32 SAMPLED_IMAGE_CAPACITY          = 8192;
        constexpr static uint32 STORAGE_IMAGE_CAPACITY          = 8192;
        constexpr static uint32 SAMPLER_CAPACITY                = 1024;

        /* --- COPY SEMANTICS --- */
        MetalResourceTable(const MetalResourceTable&) = delete;
        MetalResourceTable& operator=(const MetalResourceTable&) = delete;

        /* --- MOVE SEMANTICS --- */
        MetalResourceTable(MetalResourceTable&&) = delete;
        MetalResourceTable& operator=(MetalResourceTable&&) = delete;

        /* --- DESTRUCTOR --- */
        ~MetalResourceTable() noexcept;

    private:
        constexpr static uint32 UNIFORM_BUFFER_INDEX        = 0;
        constexpr static uint32 STORAGE_BUFFER_INDEX        = UNIFORM_BUFFER_INDEX + UNIFORM_BUFFER_CAPACITY;
        constexpr static uint32 SAMPLED_IMAGE_INDEX         = STORAGE_BUFFER_INDEX + STORAGE_BUFFER_CAPACITY;
        constexpr static uint32 STORAGE_IMAGE_INDEX         = SAMPLED_IMAGE_INDEX + SAMPLED_IMAGE_CAPACITY;
        constexpr static uint32 SAMPLER_INDEX               = STORAGE_IMAGE_INDEX + STORAGE_IMAGE_CAPACITY;

        const MetalDevice* device = nullptr;

        id<MTLArgumentEncoder> argumentEncoder = nil;
        id<MTLBuffer> argumentBuffer = nil;

        mutable std::mutex mutex = { }; // Guards the encoder and the handle managers, as resources may be created and destroyed (and command buffers be encoded) from any thread
        HandleManager<UniformBufferID, id<MTLBuffer>> uniformBuffers = { };
        HandleManager<StorageBufferID, id<MTLBuffer>> storageBuffers = { };
        HandleManager<SampledImageID, id<MTLTexture>> sampledImages = { };
        HandleManager<StorageImageID, id<MTLTexture>> storageImages = { };
        HandleManager<SamplerID> samplers = { }; // NOTE: Sampler states are not resources, so they need not be made resident

    };

}
