//
// Created by Nikolay Kanchevski on 21.11.23.
//

#include "MetalDevice.h"

#include "MetalImage.h"
#include "MetalQueue.h"
#include "MetalBuffer.h"
#include "MetalShader.h"
#include "MetalSampler.h"
#include "MetalSwapchain.h"
#include "MetalRenderPass.h"
#include "MetalFramebuffer.h"
#include "MetalResourceTable.h"
#include "MetalComputePipeline.h"
#include "MetalGraphicsPipeline.h"
#include "MetalDestructionScheduler.h"

namespace Sierra
{

    namespace
    {
        [[nodiscard]] bool DeviceDescriptionSatisfactory(const MetalDeviceDescription& description, const DeviceRequirements& requirements)
        {
            if (!description.supportsRequiredFeatures)
                return false;

            if ((description.operations & requirements.operations) != std::to_underlying(requirements.operations))
                return false;

            if ((description.supportedFeatures & requirements.features) != std::to_underlying(requirements.features))
                return false;

            if (
                description.limits.uniformBufferCapacity < requirements.limits.uniformBufferCapacity ||
                description.limits.maxStorageBufferMemorySize < requirements.limits.maxStorageBufferMemorySize ||
                description.limits.storageBufferCapacity < requirements.limits.storageBufferCapacity ||
                description.limits.maxLineImageDimensions < requirements.limits.maxLineImageDimensions ||
                description.limits.maxPlaneImageDimensions < requirements.limits.maxPlaneImageDimensions ||
                description.limits.maxVolumeImageDimensions < requirements.limits.maxVolumeImageDimensions ||
                description.limits.maxCubeImageDimensions < requirements.limits.maxCubeImageDimensions ||
                description.limits.sampledImageCapacity < requirements.limits.sampledImageCapacity ||
                description.limits.storageImageCapacity < requirements.limits.storageImageCapacity ||
                description.limits.samplerCapacity < requirements.limits.samplerCapacity ||
                description.limits.maxFramebufferWidth < requirements.limits.maxFramebufferWidth ||
                description.limits.maxFramebufferHeight < requirements.limits.maxFramebufferHeight ||
                description.limits.maxDrawIndirectCount < requirements.limits.maxDrawIndirectCount ||
                description.limits.maxWorkGroupSize.x < requirements.limits.maxWorkGroupSize.x ||
                description.limits.maxWorkGroupSize.y < requirements.limits.maxWorkGroupSize.y ||
                description.limits.maxWorkGroupSize.z < requirements.limits.maxWorkGroupSize.z ||
                description.limits.maxWorkGroupCount.x < requirements.limits.maxWorkGroupCount.x ||
                description.limits.maxWorkGroupCount.y < requirements.limits.maxWorkGroupCount.y ||
                description.limits.maxWorkGroupCount.z < requirements.limits.maxWorkGroupCount.z ||
                description.limits.highestImageSampling < requirements.limits.highestImageSampling ||
                description.limits.highestSamplerAnisotropy < requirements.limits.highestSamplerAnisotropy
            )
            {
                return false;
            }

            return true;
        }

        [[nodiscard]] u32 GetDeviceDescriptionScore(const MetalDeviceDescription& description)
        {
            // NOTE: Type outweighs everything else combined (the gap between any two types is larger than the most all other terms can add up to), so a better type always wins, and the rest only rank devices of the same type
            u32 score = 0;
            switch (description.type)
            {
                case DeviceType::Discrete:      score += 40'000; break;
                case DeviceType::Integrated:    score += 30'000; break;
                case DeviceType::Virtual:       score += 20'000; break;
                case DeviceType::CPU:           score += 10'000; break;
                case DeviceType::Unknown:       break;
            }

            // Memory is capped, as integrated GPUs report shared system RAM, and past a point more of it says little about performance
            constexpr u64 GIBIBYTE = 1024ULL * 1024ULL * 1024ULL;
            score += static_cast<u32>(glm::min(description.deviceLocalMemorySize / GIBIBYTE, 32ULL)) * 100;

            score += static_cast<u32>(std::popcount(std::to_underlying(description.supportedFeatures))) * 200;

            score += glm::min(description.limits.maxPlaneImageDimensions / 1024, 32U) * 10;
            score += static_cast<u32>(std::to_underlying(description.limits.highestImageSampling)) * 20;
            score += static_cast<u32>(std::to_underlying(description.limits.highestSamplerAnisotropy)) * 20;

            return score;
        }

        InstanceResult LoadQueueDescriptions(const MetalDevice& device, std::vector<MetalQueueDescription>& outQueueDescriptions)
        {
            std::vector<MetalQueueDescription> queueDescriptions(MetalDevice::QUEUE_COUNT);
            for (u32 i = 0; i < queueDescriptions.size(); i++)
            {
                MetalQueueDescription& queueDescription = queueDescriptions[i];

                queueDescription.commandQueue = [device.GetMetalDevice() newCommandQueue];
                if (queueDescription.commandQueue == nil)
                {
                    SR_ERROR("Could not create device [{0}], as creation of command queue of queue [{1}] failed", device.GetName(), i);
                    return InstanceResult::Unknown;
                }
                device.SetResourceName(queueDescription.commandQueue, SR_FORMAT("Command queue of queue [{0}] of device [{1}]", i, device.GetName()));

                queueDescription.semaphore = [device.GetMetalDevice() newSharedEvent];
                if (queueDescription.semaphore == nil)
                {
                    SR_ERROR("Could not create device [{0}], as creation of semaphore of queue [{1}] failed", device.GetName(), i);
                    return InstanceResult::Unknown;
                }
                device.SetResourceName(queueDescription.semaphore, SR_FORMAT("Semaphore of queue [{0}] of device [{1}]", i, device.GetName()));

                queueDescription.encoderFence = [device.GetMetalDevice() newFence];
                if (queueDescription.encoderFence == nil)
                {
                    SR_ERROR("Could not create device [{0}], as creation of encoder fence of queue [{1}] failed", device.GetName(), i);
                    return InstanceResult::Unknown;
                }
                device.SetResourceName(queueDescription.encoderFence, SR_FORMAT("Encoder fence of queue [{0}] of device [{1}]", i, device.GetName()));
            }

            outQueueDescriptions.swap(queueDescriptions);
            return InstanceResult::Success;
        }
    }

    /* --- CONSTRUCTORS --- */

    InstanceResult MetalInstance::CreateDevice(const DeviceCreateInfo& createInfo, std::unique_ptr<Device>& outDevice) const
    {
        if (const InstanceResult result = RenderingInstance::CreateDevice(createInfo, outDevice); result != InstanceResult::Success)
            return result;

        // The selected device is counted as used right away, and the device gives the count back once destroyed (which it also is if any step after this fails)
        std::optional<u32> selectedDescriptionIndex = std::nullopt;
        {
            u32 selectedDescriptionScore = 0;
            for (u32 i = 0; i < deviceDescriptions.size(); i++)
            {
                const MetalDeviceDescription& description = deviceDescriptions[i];

                if (!DeviceDescriptionSatisfactory(description, createInfo.requirements))
                    continue;

                const u32 score = GetDeviceDescriptionScore(description);
                if (!selectedDescriptionIndex.has_value() || selectedDescriptionScore < score)
                {
                    selectedDescriptionIndex = i;
                    selectedDescriptionScore = score;
                }
            }

            if (!selectedDescriptionIndex.has_value())
            {
                SR_ERROR("Cannot create device [{0}], as rendering context [{1}] found no GPU on the system, which meets its requirements", createInfo.name, GetName());
                return InstanceResult::UnsupportedFeature;
            }

            deviceDescriptions[*selectedDescriptionIndex].referenceCount++;
        }

        auto device = std::unique_ptr<MetalDevice>(new MetalDevice());
        const MetalDeviceDescription& description = deviceDescriptions[*selectedDescriptionIndex];

        device->name = createInfo.name;
        device->instance = this;
        device->descriptionIndex = *selectedDescriptionIndex;

        // Enable required features, and optional ones the device supports
        device->enabledFeatures = createInfo.requirements.features | static_cast<DeviceFeatures>(description.supportedFeatures & createInfo.optionalFeatures);

        // Create every queue, each with a semaphore of its own, as command buffers of different command queues execute in no particular order relative to each other, while values of a semaphore must only ever increase
        if (const InstanceResult queueResult = LoadQueueDescriptions(*device, device->queueDescriptions); queueResult != InstanceResult::Success)
            return queueResult;

        // Create bindless resource table, which every encoder binds
        if (const InstanceResult resourceTableResult = CreateResourceTable(*device, device->GetResourceTable()); resourceTableResult != InstanceResult::Success)
            return resourceTableResult;

        outDevice = std::move(device);
        return InstanceResult::Success;
    }

    /* --- POLLING METHODS --- */

    bool MetalDevice::SubmitToQueue(const MetalQueueSubmitInfo& submitInfo, MetalSemaphoreValue& outSignalledSemaphoreValue) const
    {
        const MetalQueueDescription& queueDescription = queueDescriptions[submitInfo.queueIndex];

        // The value is only reserved once the queue is locked, so that values are signalled in the same order command buffers are committed in
        const std::lock_guard lock(queueDescription.mutex);

        // A wait only blocks what is encoded after it, and the command buffer has already been recorded, so it is encoded into a separate one, committed right before (a queue executes its command buffers in order of committing)
        if (!submitInfo.semaphoresToWait.empty())
        {
            const id<MTLCommandBuffer> waitCommandBuffer = [queueDescription.commandQueue commandBuffer];
            if (waitCommandBuffer == nil) return false;

            SetResourceName(waitCommandBuffer, SR_FORMAT("Wait command buffer of queue [{0}] of device [{1}]", submitInfo.queueIndex, GetName()));
            for (const MetalSemaphoreValue& semaphoreValue : submitInfo.semaphoresToWait) [waitCommandBuffer encodeWaitForEvent: semaphoreValue.semaphore value: semaphoreValue.value];
            [waitCommandBuffer commit];
        }

        const u64 signalValue = queueDescription.lastSignalValue + 1;
        [submitInfo.commandBuffer encodeSignalEvent: queueDescription.semaphore value: signalValue];
        [submitInfo.commandBuffer commit];

        queueDescription.lastSignalValue = signalValue;
        outSignalledSemaphoreValue = { .semaphore = queueDescription.semaphore, .value = signalValue };
        return true;
    }

    /* --- GETTER METHODS --- */

    DeviceMemoryUsage MetalDevice::GetMemoryUsage() const
    {
        return { .usedMemorySize = GetMetalDevice().currentAllocatedSize, .budgetMemorySize = GetMetalDevice().recommendedMaxWorkingSetSize };
    }

    std::vector<MetalSemaphoreValue> MetalDevice::GetLastQueueSignalledSemaphoreValues() const
    {
        std::vector<MetalSemaphoreValue> semaphoreValues(queueDescriptions.size());
        for (size i = 0; i < queueDescriptions.size(); i++)
        {
            const std::lock_guard lock(queueDescriptions[i].mutex);
            semaphoreValues[i] = { .semaphore = queueDescriptions[i].semaphore, .value = queueDescriptions[i].lastSignalValue };
        }

        return semaphoreValues;
    }

    bool MetalDevice::IsImageFormatSupported(const ImageFormat format, const ImageUsage usage) const
    {
        const id<MTLDevice> device = GetMetalDevice();

        // No 64-bit format is supported by Metal
        if (ImageFormatToChannelMemorySize(format) == 8) return false;

        // Get pixel format
        const MTLPixelFormat pixelFormat = ImageFormatToPixelFormat(format);

        #pragma clang diagnostic push
        #pragma ide diagnostic ignored "bugprone-branch-clone"

        /* === Reference: https://developer.apple.com/metal/Metal-Feature-Set-Tables.pdf === */
        switch (pixelFormat)
        {
            case MTLPixelFormatInvalid:               return false;
            case MTLPixelFormatR8Sint:                return !(usage & ImageUsage::ResolverAttachment) && !(usage & ImageUsage::Filter);
            case MTLPixelFormatR8Uint:                return !(usage & ImageUsage::ResolverAttachment) && !(usage & ImageUsage::Filter);
            case MTLPixelFormatR8Unorm:               return true;
            case MTLPixelFormatR8Unorm_sRGB:          return true;
            case MTLPixelFormatR16Sint:               return !(usage & ImageUsage::ResolverAttachment) && !(usage & ImageUsage::Filter);
            case MTLPixelFormatR16Uint:               return !(usage & ImageUsage::ResolverAttachment) && !(usage & ImageUsage::Filter);
            case MTLPixelFormatR16Snorm:              return !(usage & ImageUsage::ResolverAttachment);
            case MTLPixelFormatR16Unorm:              return !(usage & ImageUsage::ResolverAttachment);
            case MTLPixelFormatR16Float:              return true;
            case MTLPixelFormatR32Sint:               return !(usage & ImageUsage::ResolverAttachment) && !(usage & ImageUsage::Filter);
            case MTLPixelFormatR32Uint:               return !(usage & ImageUsage::ResolverAttachment) && !(usage & ImageUsage::Filter);
            case MTLPixelFormatR32Float:              return [device supportsFamily: MTLGPUFamilyApple8] || !(usage & ImageUsage::Filter);
            case MTLPixelFormatRG8Sint:               return !(usage & ImageUsage::Filter);
            case MTLPixelFormatRG8Uint:               return !(usage & ImageUsage::Filter);
            case MTLPixelFormatRG8Unorm:              return true;
            case MTLPixelFormatRG8Unorm_sRGB:         return [device supportsFamily: MTLGPUFamilyApple2];
            case MTLPixelFormatRG16Sint:              return !(usage & ImageUsage::Filter);
            case MTLPixelFormatRG16Uint:              return !(usage & ImageUsage::Filter);
            case MTLPixelFormatRG16Snorm:             return !(usage & ImageUsage::ResolverAttachment);
            case MTLPixelFormatRG16Unorm:             return !(usage & ImageUsage::ResolverAttachment);
            case MTLPixelFormatRG16Float:             return true;
            case MTLPixelFormatRG32Sint:              return [device supportsFamily: MTLGPUFamilyApple7] && !(usage & ImageUsage::Filter);
            case MTLPixelFormatRG32Uint:              return [device supportsFamily: MTLGPUFamilyApple7] && !(usage & ImageUsage::Filter);
            case MTLPixelFormatRG32Float:             return [device supportsFamily: MTLGPUFamilyApple9];
            case MTLPixelFormatRGBA8Sint:             return !(usage & ImageUsage::Filter);
            case MTLPixelFormatRGBA8Uint:             return !(usage & ImageUsage::Filter);
            case MTLPixelFormatRGBA8Unorm:            return true;
            case MTLPixelFormatRGBA8Unorm_sRGB:       return true;
            case MTLPixelFormatRGBA16Sint:            return !(usage & ImageUsage::ColorAttachment) && !(usage & ImageUsage::DepthAttachment) && !(usage & ImageUsage::ResolverAttachment);
            case MTLPixelFormatRGBA16Uint:            return !(usage & ImageUsage::ColorAttachment) && !(usage & ImageUsage::DepthAttachment) && !(usage & ImageUsage::ResolverAttachment);
            case MTLPixelFormatRGBA16Snorm:           return !(usage & ImageUsage::ResolverAttachment);
            case MTLPixelFormatRGBA16Unorm:           return !(usage & ImageUsage::ResolverAttachment);
            case MTLPixelFormatRGBA16Float:           return true;
            case MTLPixelFormatRGBA32Sint:            return !(usage & ImageUsage::ResolverAttachment) && !(usage & ImageUsage::Filter);
            case MTLPixelFormatRGBA32Uint:            return !(usage & ImageUsage::ResolverAttachment) && !(usage & ImageUsage::Filter);
            case MTLPixelFormatRGBA32Float:           return [device supportsFamily: MTLGPUFamilyApple9] || (!(usage & ImageUsage::Filter) && !(usage & ImageUsage::ResolverAttachment));
            case MTLPixelFormatBGRA8Unorm:            return true;
            case MTLPixelFormatBGRA8Unorm_sRGB:       return true;
            case MTLPixelFormatDepth16Unorm:          return [device supportsFamily: MTLGPUFamilyApple3] || !(usage & ImageUsage::ResolverAttachment);
            case MTLPixelFormatDepth32Float:          return ([device supportsFamily: MTLGPUFamilyApple3] || !(usage & ImageUsage::ResolverAttachment)) && ([device supportsFamily: MTLGPUFamilyMac2] || !(usage & ImageUsage::Filter));
            case MTLPixelFormatBC1_RGBA:
            case MTLPixelFormatBC1_RGBA_sRGB:
            case MTLPixelFormatBC3_RGBA:
            case MTLPixelFormatBC3_RGBA_sRGB:
            case MTLPixelFormatBC4_RUnorm:
            case MTLPixelFormatBC4_RSnorm:
            case MTLPixelFormatBC6H_RGBFloat:
            case MTLPixelFormatBC6H_RGBUfloat:
            case MTLPixelFormatBC7_RGBAUnorm:
            case MTLPixelFormatBC7_RGBAUnorm_sRGB:    return device.supportsBCTextureCompression;
            default:                                  break;
        }

        return false;
    }

    #pragma clang diagnostic pop

    /* --- SETTER METHODS --- */

    void MetalDevice::SetResourceName(const MTLResource* resource, const std::string_view resourceName) const
    {
        NSString* const label = [[NSString alloc] initWithBytes: resourceName.data() length: resourceName.size() encoding: NSUTF8StringEncoding];
        [((__bridge id) resource) performSelector: @selector(setLabel:) withObject: label];
        [label release];
    }

    /* --- DESTRUCTOR --- */

    MetalDevice::~MetalDevice()
    {
        GetDescription().referenceCount--;

        [resourceTable.argumentEncoder release];
        [resourceTable.argumentBuffer release];

        for (const MetalQueueDescription& queueDescription : queueDescriptions)
        {
            [queueDescription.encoderFence release];
            [queueDescription.semaphore release];
            [queueDescription.commandQueue release];
        }
    }

    /* --- PRIVATE METHODS --- */

    InstanceResult MetalInstance::CreateResourceTable(const MetalDevice& device, MetalResourceTable& outResourceTable) const
    {
        outResourceTable.device = &device;

        // Set up argument descriptors
        constexpr u32 ARGUMENT_BUFFER_INDEX_COUNT = 5;
        NSMutableArray<MTLArgumentDescriptor*>* const argumentDescriptors = [NSMutableArray arrayWithCapacity: ARGUMENT_BUFFER_INDEX_COUNT];

        [argumentDescriptors addObject: [MTLArgumentDescriptor argumentDescriptor]];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_UNIFORM_BUFFER_INDEX] setDataType: MTLDataTypePointer];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_UNIFORM_BUFFER_INDEX] setIndex: MetalResourceTable::UNIFORM_BUFFER_INDEX];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_UNIFORM_BUFFER_INDEX] setAccess: MTLBindingAccessReadOnly];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_UNIFORM_BUFFER_INDEX] setArrayLength: MetalResourceTable::UNIFORM_BUFFER_CAPACITY];

        [argumentDescriptors addObject: [MTLArgumentDescriptor argumentDescriptor]];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_STORAGE_BUFFER_INDEX] setDataType: MTLDataTypePointer];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_STORAGE_BUFFER_INDEX] setIndex: MetalResourceTable::STORAGE_BUFFER_INDEX];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_STORAGE_BUFFER_INDEX] setAccess: MTLBindingAccessReadWrite];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_STORAGE_BUFFER_INDEX] setArrayLength: MetalResourceTable::STORAGE_BUFFER_CAPACITY];

        [argumentDescriptors addObject: [MTLArgumentDescriptor argumentDescriptor]];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_SAMPLED_IMAGE_INDEX] setDataType: MTLDataTypeTexture];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_SAMPLED_IMAGE_INDEX] setIndex: MetalResourceTable::SAMPLED_IMAGE_INDEX];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_SAMPLED_IMAGE_INDEX] setAccess: MTLBindingAccessReadOnly];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_SAMPLED_IMAGE_INDEX] setTextureType: MTLTextureTypeCube]; // This covers all texture types
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_SAMPLED_IMAGE_INDEX] setArrayLength: MetalResourceTable::SAMPLED_IMAGE_CAPACITY];

        [argumentDescriptors addObject: [MTLArgumentDescriptor argumentDescriptor]];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_STORAGE_IMAGE_INDEX] setDataType: MTLDataTypeTexture];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_STORAGE_IMAGE_INDEX] setIndex: MetalResourceTable::STORAGE_IMAGE_INDEX];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_STORAGE_IMAGE_INDEX] setAccess: MTLBindingAccessReadWrite];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_STORAGE_IMAGE_INDEX] setTextureType: MTLTextureTypeCube]; // This covers all texture types
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_STORAGE_IMAGE_INDEX] setArrayLength: MetalResourceTable::STORAGE_IMAGE_CAPACITY];

        [argumentDescriptors addObject: [MTLArgumentDescriptor argumentDescriptor]];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_SAMPLER_INDEX] setDataType: MTLDataTypeSampler];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_SAMPLER_INDEX] setIndex: MetalResourceTable::SAMPLER_INDEX];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_SAMPLER_INDEX] setAccess: MTLBindingAccessReadOnly];
        [[argumentDescriptors objectAtIndex: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_SAMPLER_INDEX] setArrayLength: MetalResourceTable::SAMPLER_CAPACITY];

        // Create encoder
        outResourceTable.argumentEncoder = [device.GetMetalDevice() newArgumentEncoderWithArguments: argumentDescriptors];
        if (outResourceTable.argumentEncoder == nil)
        {
            SR_ERROR("Could not create device [{0}], as creation of argument encoder of its resource table failed", device.GetName());
            return InstanceResult::Unknown;
        }
        device.SetResourceName(outResourceTable.argumentEncoder, SR_FORMAT("Argument encoder of resource table of device [{0}]", device.GetName()));

        // Create argument buffer
        outResourceTable.argumentBuffer = [device.GetMetalDevice() newBufferWithLength: [outResourceTable.argumentEncoder encodedLength] options: MTLResourceStorageModeShared | MTLResourceHazardTrackingModeUntracked];
        if (outResourceTable.argumentBuffer == nil)
        {
            SR_ERROR("Could not create device [{0}], as creation of argument buffer of its resource table failed", device.GetName());
            return InstanceResult::Unknown;
        }
        device.SetResourceName(outResourceTable.argumentBuffer, SR_FORMAT("Argument buffer of resource table of device [{0}]", device.GetName()));

        // Assign argument buffer
        [outResourceTable.argumentEncoder setArgumentBuffer: outResourceTable.argumentBuffer offset: 0];

        return InstanceResult::Success;
    }

}
