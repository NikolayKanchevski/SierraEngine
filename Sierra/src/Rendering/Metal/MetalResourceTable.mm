//
// Created by Nikolay Kanchevski on 16.03.24.
//

#include "MetalResourceTable.h"

#include "MetalDevice.h"

namespace Sierra
{

    /* --- POLLING METHODS --- */

    BufferID MetalResourceTable::AddBuffer(const id<MTLBuffer> uniformBuffer, const id<MTLBuffer> storageBuffer)
    {
        const std::lock_guard lock(mutex);

        BufferID ID;
        static_cast<void>(buffers.AddItem(ID, uniformBuffer, storageBuffer));
        if ((uniformBuffer != nil && std::to_underlying(ID) >= UNIFORM_BUFFER_CAPACITY) || (storageBuffer != nil && std::to_underlying(ID) >= STORAGE_BUFFER_CAPACITY))
        {
            buffers.RemoveItem(ID);
            SR_THROW_IF(true, InvalidOperationError(SR_FORMAT("Cannot add buffer to resource table of device [{0}], as all of its slots are taken", device->GetName())));
            return { };
        }

        if (uniformBuffer != nil) [argumentEncoder setBuffer: uniformBuffer offset: 0 atIndex: UNIFORM_BUFFER_INDEX + std::to_underlying(ID)];
        if (storageBuffer != nil) [argumentEncoder setBuffer: storageBuffer offset: 0 atIndex: STORAGE_BUFFER_INDEX + std::to_underlying(ID)];
        return ID;
    }

    ImageID MetalResourceTable::AddImage(const id<MTLTexture> sampledTexture, const id<MTLTexture> storageTexture)
    {
        const std::lock_guard lock(mutex);

        ImageID ID;
        static_cast<void>(images.AddItem(ID, sampledTexture, storageTexture));
        if ((sampledTexture != nil && std::to_underlying(ID) >= SAMPLED_IMAGE_CAPACITY) || (storageTexture != nil && std::to_underlying(ID) >= STORAGE_IMAGE_CAPACITY))
        {
            images.RemoveItem(ID);
            SR_THROW_IF(true, InvalidOperationError(SR_FORMAT("Cannot add image to resource table of device [{0}], as all of its slots are taken", device->GetName())));
            return { };
        }

        if (sampledTexture != nil) [argumentEncoder setTexture: sampledTexture atIndex: SAMPLED_IMAGE_INDEX + std::to_underlying(ID)];
        if (storageTexture != nil) [argumentEncoder setTexture: storageTexture atIndex: STORAGE_IMAGE_INDEX + std::to_underlying(ID)];
        return ID;
    }

    SamplerID MetalResourceTable::AddSampler(const id<MTLSamplerState> samplerState)
    {
        const std::lock_guard lock(mutex);

        const SamplerID ID = samplers.AddItem();
        if (std::to_underlying(ID) >= SAMPLER_CAPACITY)
        {
            samplers.RemoveItem(ID);
            SR_THROW_IF(true, InvalidOperationError(SR_FORMAT("Cannot add sampler to resource table of device [{0}], as all [{1}] of its slots are taken", device->GetName(), SAMPLER_CAPACITY)));
            return { };
        }

        [argumentEncoder setSamplerState: samplerState atIndex: SAMPLER_INDEX + std::to_underlying(ID)];
        return ID;
    }

    // NOTE: Resources are only destroyed once the GPU is done with them (see DestructionScheduler), so their slots can be cleared, and reused, right away

    void MetalResourceTable::RemoveBuffer(const BufferID ID)
    {
        const std::lock_guard lock(mutex);

        const BufferSlot* const slot = buffers.GetItem(ID);
        if (slot == nullptr) return;

        if (slot->uniformBuffer != nil) [argumentEncoder setBuffer: nil offset: 0 atIndex: UNIFORM_BUFFER_INDEX + std::to_underlying(ID)];
        if (slot->storageBuffer != nil) [argumentEncoder setBuffer: nil offset: 0 atIndex: STORAGE_BUFFER_INDEX + std::to_underlying(ID)];
        buffers.RemoveItem(ID);
    }

    void MetalResourceTable::RemoveImage(const ImageID ID)
    {
        const std::lock_guard lock(mutex);

        const ImageSlot* const slot = images.GetItem(ID);
        if (slot == nullptr) return;

        if (slot->sampledTexture != nil) [argumentEncoder setTexture: nil atIndex: SAMPLED_IMAGE_INDEX + std::to_underlying(ID)];
        if (slot->storageTexture != nil) [argumentEncoder setTexture: nil atIndex: STORAGE_IMAGE_INDEX + std::to_underlying(ID)];
        images.RemoveItem(ID);
    }

    void MetalResourceTable::RemoveSampler(const SamplerID ID)
    {
        const std::lock_guard lock(mutex);
        if (samplers.RemoveItem(ID)) [argumentEncoder setSamplerState: nil atIndex: SAMPLER_INDEX + std::to_underlying(ID)];
    }

    void MetalResourceTable::BindToRenderEncoder(const id<MTLRenderCommandEncoder> renderEncoder) const
    {
        [renderEncoder setVertexBuffer: argumentBuffer offset: 0 atIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_INDEX];
        [renderEncoder setFragmentBuffer: argumentBuffer offset: 0 atIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_INDEX];

        // Resources referenced through argument buffers are not tracked by Metal, so all of them are made resident, as which ones shaders will access is unknown
        const std::lock_guard lock(mutex);
        constexpr MTLRenderStages STAGES = MTLRenderStageVertex | MTLRenderStageFragment;
        buffers.ForEach([renderEncoder](const BufferSlot& slot) -> void
        {
            if (slot.storageBuffer != nil) [renderEncoder useResource: slot.storageBuffer usage: MTLResourceUsageRead | MTLResourceUsageWrite stages: STAGES];
            else [renderEncoder useResource: slot.uniformBuffer usage: MTLResourceUsageRead stages: STAGES];
        });
        images.ForEach([renderEncoder](const ImageSlot& slot) -> void
        {
            if (slot.sampledTexture != nil && slot.sampledTexture != slot.storageTexture) [renderEncoder useResource: slot.sampledTexture usage: MTLResourceUsageRead stages: STAGES];
            if (slot.storageTexture != nil) [renderEncoder useResource: slot.storageTexture usage: MTLResourceUsageRead | MTLResourceUsageWrite stages: STAGES];
        });
    }

    void MetalResourceTable::BindToComputeEncoder(const id<MTLComputeCommandEncoder> computeEncoder) const
    {
        [computeEncoder setBuffer: argumentBuffer offset: 0 atIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_INDEX];

        // Resources referenced through argument buffers are not tracked by Metal, so all of them are made resident, as which ones shaders will access is unknown
        const std::lock_guard lock(mutex);
        buffers.ForEach([computeEncoder](const BufferSlot& slot) -> void
        {
            if (slot.storageBuffer != nil) [computeEncoder useResource: slot.storageBuffer usage: MTLResourceUsageRead | MTLResourceUsageWrite];
            else [computeEncoder useResource: slot.uniformBuffer usage: MTLResourceUsageRead];
        });
        images.ForEach([computeEncoder](const ImageSlot& slot) -> void
        {
            if (slot.sampledTexture != nil && slot.sampledTexture != slot.storageTexture) [computeEncoder useResource: slot.sampledTexture usage: MTLResourceUsageRead];
            if (slot.storageTexture != nil) [computeEncoder useResource: slot.storageTexture usage: MTLResourceUsageRead | MTLResourceUsageWrite];
        });
    }

}
