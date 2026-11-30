//
// Created by Nikolay Kanchevski on 16.03.24.
//

#include "MetalResourceTable.h"

#include "MetalDevice.h"
#include "../DeviceErrors.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    MetalResourceTable::MetalResourceTable(const MetalDevice& givenDevice)
        : device(&givenDevice)
    {
        SR_THROW_IF(device->GetMetalDevice().argumentBuffersSupport != MTLArgumentBuffersTier2, UnsupportedFeatureError(SR_FORMAT("Cannot create resource table of device [{0}], as it does not support tier 2 argument buffers", device->GetName())));

        // Set up argument descriptors
        constexpr uint32 ARGUMENT_BUFFER_INDEX_COUNT = 5;
        NSMutableArray<MTLArgumentDescriptor*>* const argumentDescriptors = [NSMutableArray arrayWithCapacity: ARGUMENT_BUFFER_INDEX_COUNT];

        [argumentDescriptors addObject: [MTLArgumentDescriptor argumentDescriptor]];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_UNIFORM_BUFFER_INDEX] setDataType: MTLDataTypePointer];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_UNIFORM_BUFFER_INDEX] setIndex: UNIFORM_BUFFER_INDEX];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_UNIFORM_BUFFER_INDEX] setAccess: MTLBindingAccessReadOnly];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_UNIFORM_BUFFER_INDEX] setArrayLength: UNIFORM_BUFFER_CAPACITY];

        [argumentDescriptors addObject: [MTLArgumentDescriptor argumentDescriptor]];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_STORAGE_BUFFER_INDEX] setDataType: MTLDataTypePointer];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_STORAGE_BUFFER_INDEX] setIndex: STORAGE_BUFFER_INDEX];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_STORAGE_BUFFER_INDEX] setAccess: MTLBindingAccessReadWrite];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_STORAGE_BUFFER_INDEX] setArrayLength: STORAGE_BUFFER_CAPACITY];

        [argumentDescriptors addObject: [MTLArgumentDescriptor argumentDescriptor]];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_SAMPLED_IMAGE_INDEX] setDataType: MTLDataTypeTexture];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_SAMPLED_IMAGE_INDEX] setIndex: SAMPLED_IMAGE_INDEX];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_SAMPLED_IMAGE_INDEX] setAccess: MTLBindingAccessReadOnly];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_SAMPLED_IMAGE_INDEX] setTextureType: MTLTextureTypeCube]; // This covers all texture types
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_SAMPLED_IMAGE_INDEX] setArrayLength: SAMPLED_IMAGE_CAPACITY];

        [argumentDescriptors addObject: [MTLArgumentDescriptor argumentDescriptor]];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_STORAGE_IMAGE_INDEX] setDataType: MTLDataTypeTexture];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_STORAGE_IMAGE_INDEX] setIndex: STORAGE_IMAGE_INDEX];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_STORAGE_IMAGE_INDEX] setAccess: MTLBindingAccessReadWrite];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_STORAGE_IMAGE_INDEX] setTextureType: MTLTextureTypeCube]; // This covers all texture types
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_STORAGE_IMAGE_INDEX] setArrayLength: STORAGE_IMAGE_CAPACITY];

        [argumentDescriptors addObject: [MTLArgumentDescriptor argumentDescriptor]];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_SAMPLER_INDEX] setDataType: MTLDataTypeSampler];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_SAMPLER_INDEX] setIndex: SAMPLER_INDEX];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_SAMPLER_INDEX] setAccess: MTLBindingAccessReadOnly];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_SAMPLER_INDEX] setArrayLength: SAMPLER_CAPACITY];

        // Create encoder
        argumentEncoder = [device->GetMetalDevice() newArgumentEncoderWithArguments: argumentDescriptors];
        device->SetResourceName(argumentEncoder, SR_FORMAT("Argument encoder of resource table of device [{0}]", device->GetName()));

        // Create argument buffer
        argumentBuffer = [device->GetMetalDevice() newBufferWithLength: [argumentEncoder encodedLength] options: MTLResourceStorageModeShared | MTLResourceHazardTrackingModeUntracked];
        SR_THROW_IF(argumentBuffer == nil, UnknownDeviceError(SR_FORMAT("Could not create resource table of device [{0}], as creation of argument buffer failed", device->GetName())));
        device->SetResourceName(argumentBuffer, SR_FORMAT("Argument buffer of resource table of device [{0}]", device->GetName()));

        // Assign argument buffer
        [argumentEncoder setArgumentBuffer: argumentBuffer offset: 0];
    }

    /* --- POLLING METHODS --- */

    UniformBufferID MetalResourceTable::AddUniformBuffer(const id<MTLBuffer> buffer)
    {
        const std::lock_guard lock(mutex);

        const UniformBufferID ID = uniformBuffers.AddItem(buffer);
        if (ID.GetValue() >= UNIFORM_BUFFER_CAPACITY)
        {
            uniformBuffers.RemoveItem(ID);
            SR_THROW_IF(true, InvalidOperationError(SR_FORMAT("Cannot add uniform buffer to resource table of device [{0}], as all [{1}] of its slots are taken", device->GetName(), UNIFORM_BUFFER_CAPACITY)));
            return { };
        }

        [argumentEncoder setBuffer: buffer offset: 0 atIndex: UNIFORM_BUFFER_INDEX + ID.GetValue()];
        return ID;
    }

    StorageBufferID MetalResourceTable::AddStorageBuffer(const id<MTLBuffer> buffer)
    {
        const std::lock_guard lock(mutex);

        const StorageBufferID ID = storageBuffers.AddItem(buffer);
        if (ID.GetValue() >= STORAGE_BUFFER_CAPACITY)
        {
            storageBuffers.RemoveItem(ID);
            SR_THROW_IF(true, InvalidOperationError(SR_FORMAT("Cannot add storage buffer to resource table of device [{0}], as all [{1}] of its slots are taken", device->GetName(), STORAGE_BUFFER_CAPACITY)));
            return { };
        }

        [argumentEncoder setBuffer: buffer offset: 0 atIndex: STORAGE_BUFFER_INDEX + ID.GetValue()];
        return ID;
    }

    SampledImageID MetalResourceTable::AddSampledImage(const id<MTLTexture> texture)
    {
        const std::lock_guard lock(mutex);

        const SampledImageID ID = sampledImages.AddItem(texture);
        if (ID.GetValue() >= SAMPLED_IMAGE_CAPACITY)
        {
            sampledImages.RemoveItem(ID);
            SR_THROW_IF(true, InvalidOperationError(SR_FORMAT("Cannot add sampled image to resource table of device [{0}], as all [{1}] of its slots are taken", device->GetName(), SAMPLED_IMAGE_CAPACITY)));
            return { };
        }

        [argumentEncoder setTexture: texture atIndex: SAMPLED_IMAGE_INDEX + ID.GetValue()];
        return ID;
    }

    StorageImageID MetalResourceTable::AddStorageImage(const id<MTLTexture> texture)
    {
        const std::lock_guard lock(mutex);

        const StorageImageID ID = storageImages.AddItem(texture);
        if (ID.GetValue() >= STORAGE_IMAGE_CAPACITY)
        {
            storageImages.RemoveItem(ID);
            SR_THROW_IF(true, InvalidOperationError(SR_FORMAT("Cannot add storage image to resource table of device [{0}], as all [{1}] of its slots are taken", device->GetName(), STORAGE_IMAGE_CAPACITY)));
            return { };
        }

        [argumentEncoder setTexture: texture atIndex: STORAGE_IMAGE_INDEX + ID.GetValue()];
        return ID;
    }

    SamplerID MetalResourceTable::AddSampler(const id<MTLSamplerState> samplerState)
    {
        const std::lock_guard lock(mutex);

        const SamplerID ID = samplers.AddItem();
        if (ID.GetValue() >= SAMPLER_CAPACITY)
        {
            samplers.RemoveItem(ID);
            SR_THROW_IF(true, InvalidOperationError(SR_FORMAT("Cannot add sampler to resource table of device [{0}], as all [{1}] of its slots are taken", device->GetName(), SAMPLER_CAPACITY)));
            return { };
        }

        [argumentEncoder setSamplerState: samplerState atIndex: SAMPLER_INDEX + ID.GetValue()];
        return ID;
    }

    // NOTE: Resources are only destroyed once the GPU is done with them (see DestructionScheduler), so their slots can be cleared, and reused, right away

    void MetalResourceTable::RemoveUniformBuffer(const UniformBufferID ID) noexcept
    {
        if (!ID.HasValue()) return;

        const std::lock_guard lock(mutex);
        if (uniformBuffers.RemoveItem(ID)) [argumentEncoder setBuffer: nil offset: 0 atIndex: UNIFORM_BUFFER_INDEX + ID.GetValue()];
    }

    void MetalResourceTable::RemoveStorageBuffer(const StorageBufferID ID) noexcept
    {
        if (!ID.HasValue()) return;

        const std::lock_guard lock(mutex);
        if (storageBuffers.RemoveItem(ID)) [argumentEncoder setBuffer: nil offset: 0 atIndex: STORAGE_BUFFER_INDEX + ID.GetValue()];
    }

    void MetalResourceTable::RemoveSampledImage(const SampledImageID ID) noexcept
    {
        if (!ID.HasValue()) return;

        const std::lock_guard lock(mutex);
        if (sampledImages.RemoveItem(ID)) [argumentEncoder setTexture: nil atIndex: SAMPLED_IMAGE_INDEX + ID.GetValue()];
    }

    void MetalResourceTable::RemoveStorageImage(const StorageImageID ID) noexcept
    {
        if (!ID.HasValue()) return;

        const std::lock_guard lock(mutex);
        if (storageImages.RemoveItem(ID)) [argumentEncoder setTexture: nil atIndex: STORAGE_IMAGE_INDEX + ID.GetValue()];
    }

    void MetalResourceTable::RemoveSampler(const SamplerID ID) noexcept
    {
        if (!ID.HasValue()) return;

        const std::lock_guard lock(mutex);
        if (samplers.RemoveItem(ID)) [argumentEncoder setSamplerState: nil atIndex: SAMPLER_INDEX + ID.GetValue()];
    }

    void MetalResourceTable::BindToRenderEncoder(const id<MTLRenderCommandEncoder> renderEncoder) const
    {
        [renderEncoder setVertexBuffer: argumentBuffer offset: 0 atIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_INDEX];
        [renderEncoder setFragmentBuffer: argumentBuffer offset: 0 atIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_INDEX];

        // Resources referenced through argument buffers are not tracked by Metal, so all of them are made resident, as which ones shaders will access is unknown
        const std::lock_guard lock(mutex);
        uniformBuffers.ForEach([renderEncoder](const id<MTLBuffer> resource) -> void { [renderEncoder useResource: resource usage: MTLResourceUsageRead stages: MTLRenderStageVertex | MTLRenderStageFragment]; });
        storageBuffers.ForEach([renderEncoder](const id<MTLBuffer> resource) -> void { [renderEncoder useResource: resource usage: MTLResourceUsageRead | MTLResourceUsageWrite stages: MTLRenderStageVertex | MTLRenderStageFragment]; });
        sampledImages.ForEach([renderEncoder](const id<MTLTexture> resource) -> void { [renderEncoder useResource: resource usage: MTLResourceUsageRead stages: MTLRenderStageVertex | MTLRenderStageFragment]; });
        storageImages.ForEach([renderEncoder](const id<MTLTexture> resource) -> void { [renderEncoder useResource: resource usage: MTLResourceUsageRead | MTLResourceUsageWrite stages: MTLRenderStageVertex | MTLRenderStageFragment]; });
    }

    void MetalResourceTable::BindToComputeEncoder(const id<MTLComputeCommandEncoder> computeEncoder) const
    {
        [computeEncoder setBuffer: argumentBuffer offset: 0 atIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_INDEX];

        // Resources referenced through argument buffers are not tracked by Metal, so all of them are made resident, as which ones shaders will access is unknown
        const std::lock_guard lock(mutex);
        uniformBuffers.ForEach([computeEncoder](const id<MTLBuffer> resource) -> void { [computeEncoder useResource: resource usage: MTLResourceUsageRead]; });
        storageBuffers.ForEach([computeEncoder](const id<MTLBuffer> resource) -> void { [computeEncoder useResource: resource usage: MTLResourceUsageRead | MTLResourceUsageWrite]; });
        sampledImages.ForEach([computeEncoder](const id<MTLTexture> resource) -> void { [computeEncoder useResource: resource usage: MTLResourceUsageRead]; });
        storageImages.ForEach([computeEncoder](const id<MTLTexture> resource) -> void { [computeEncoder useResource: resource usage: MTLResourceUsageRead | MTLResourceUsageWrite]; });
    }

    /* --- DESTRUCTOR --- */

    MetalResourceTable::~MetalResourceTable() noexcept
    {
        [argumentEncoder release];
        [argumentBuffer release];
    }

}
