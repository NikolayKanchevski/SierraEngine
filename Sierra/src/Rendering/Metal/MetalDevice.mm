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
#include "../DeviceErrors.h"
#include "MetalRenderPass.h"
#include "MetalFramebuffer.h"
#include "MetalResourceTable.h"
#include "MetalComputePipeline.h"
#include "MetalGraphicsPipeline.h"
#include "MetalDestructionScheduler.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    MetalDevice::MetalDevice(const MetalInstance& givenContext, const id<MTLDevice> device, const DeviceCreateInfo& createInfo)
        : Device(createInfo), MetalResource(createInfo.name), context(&givenContext), device(device)
    {
        SR_THROW_IF(device == nil, InvalidValueError(SR_FORMAT("Cannot create Metal device [{0}], as specified device must not be null", createInfo.name)));

        #if SR_ENABLE_LOGGING
            setenv("MTL_DEBUG_LAYER", "1", true);
            setenv("MTL_DEBUG_LAYER_ERROR_MODE", "assert", true);
            setenv("MTL_DEBUG_LAYER_VALIDATE_LOAD_ACTIONS", "1", true);
            setenv("MTL_DEBUG_LAYER_VALIDATE_STORE_ACTIONS", "1", true);
            setenv("MTL_DEBUG_LAYER_VALIDATE_UNRETAINED_RESOURCES", "0x4", true);
            setenv("MTL_SHADER_VALIDATION", "1", true);
            setenv("MTL_HUD_ENABLED", "1", true);
        #endif

        driverVersion = Version({
            static_cast<uint8>(NSProcessInfo.processInfo.operatingSystemVersion.majorVersion),
            static_cast<uint8>(NSProcessInfo.processInfo.operatingSystemVersion.minorVersion),
            static_cast<uint8>(NSProcessInfo.processInfo.operatingSystemVersion.patchVersion)
        });

        // Create command queue, which every queue uses
        commandQueue = [device newCommandQueue];
        SR_THROW_IF(commandQueue == nil, UnknownDeviceError(SR_FORMAT("Could not create device [{0}], as creation of command queue failed", GetName())));
        SetResourceName(commandQueue, SR_FORMAT("Command queue of device [{0}]", GetName()));

        // Create synchronization
        semaphore = [device newSharedEvent];
        SR_THROW_IF(semaphore == nil, UnknownDeviceError(SR_FORMAT("Could not create device [{0}], as creation of shared signal semaphore failed", GetName())));

        encoderFence = [device newFence];
        SR_THROW_IF(encoderFence == nil, UnknownDeviceError(SR_FORMAT("Could not create device [{0}], as creation of encoder fence failed", GetName())));
        SetResourceName(encoderFence, SR_FORMAT("Encoder fence of device [{0}]", GetName()));

        // Every resource accessible from shaders is written to this single argument buffer, which encoders bind themselves
        resourceTable = std::make_unique<MetalResourceTable>(*this);
    }

    /* --- POLLING METHODS --- */

    uint64 MetalDevice::CommitCommandBuffer(const id<MTLCommandBuffer> commandBuffer, const uint64 semaphoreValueToWait) const
    {
        // The value is only reserved once locked, so that values are signalled in the same order command buffers are committed in
        const std::lock_guard lock(*commitMutex);

        // A wait only blocks what is encoded after it, and the command buffer has already been recorded, so it is encoded into a separate one, committed right before (a queue executes its command buffers in order of committing)
        if (semaphoreValueToWait > 0)
        {
            const id<MTLCommandBuffer> waitCommandBuffer = [commandQueue commandBuffer];
            SetResourceName(waitCommandBuffer, SR_FORMAT("Wait command buffer of device [{0}]", GetName()));
            [waitCommandBuffer encodeWaitForEvent: semaphore value: semaphoreValueToWait];
            [waitCommandBuffer commit];
        }

        const uint64 signalValue = lastSemaphoreSignalValue + 1;
        [commandBuffer encodeSignalEvent: semaphore value: signalValue];
        [commandBuffer commit];

        lastSemaphoreSignalValue = signalValue;
        return signalValue;
    }

    /* --- GETTER METHODS --- */

    uint64 MetalDevice::GetLastSemaphoreSignalValue() const
    {
        const std::lock_guard lock(*commitMutex);
        return lastSemaphoreSignalValue;
    }

    /* --- POLLING METHODS --- */

    std::unique_ptr<Buffer> MetalDevice::CreateBuffer(const BufferCreateInfo& createInfo) const
    {
        return std::make_unique<MetalBuffer>(*this, createInfo);
    }

    std::unique_ptr<Image> MetalDevice::CreateImage(const ImageCreateInfo& createInfo) const
    {
        return std::make_unique<MetalImage>(*this, createInfo);
    }

    std::unique_ptr<Sampler> MetalDevice::CreateSampler(const SamplerCreateInfo& createInfo) const
    {
        return std::make_unique<MetalSampler>(*this, createInfo);
    }

    std::unique_ptr<RenderPass> MetalDevice::CreateRenderPass(const RenderPassCreateInfo& createInfo) const
    {
        return std::make_unique<MetalRenderPass>(*this, createInfo);
    }

    std::unique_ptr<Framebuffer> MetalDevice::CreateFramebuffer(const FramebufferCreateInfo& createInfo) const
    {
        return std::make_unique<MetalFramebuffer>(*this, createInfo);
    }

    std::unique_ptr<Swapchain> MetalDevice::CreateSwapchain(const SwapchainCreateInfo& createInfo) const
    {
        return std::make_unique<MetalSwapchain>(*this, createInfo);
    }

    std::unique_ptr<Shader> MetalDevice::CreateShader(const ShaderCreateInfo& createInfo) const
    {
        return std::make_unique<MetalShader>(*this, createInfo);
    }

    std::unique_ptr<GraphicsPipeline> MetalDevice::CreateGraphicsPipeline(const GraphicsPipelineCreateInfo& createInfo) const
    {
        return std::make_unique<MetalGraphicsPipeline>(*this, createInfo);
    }

    std::unique_ptr<ComputePipeline> MetalDevice::CreateComputePipeline(const ComputePipelineCreateInfo& createInfo) const
    {
        return std::make_unique<MetalComputePipeline>(*this, createInfo);
    }

    std::unique_ptr<Queue> MetalDevice::CreateQueue(const QueueCreateInfo& createInfo) const
    {
        return std::make_unique<MetalQueue>(*this, createInfo);
    }

    std::unique_ptr<Sierra::DestructionScheduler> MetalDevice::CreateDestructionScheduler(const DestructionSchedulerCreateInfo& createInfo) const
    {
        return std::make_unique<MetalDestructionScheduler>(*this, createInfo);
    }

    /* --- SETTER METHODS --- */

    void MetalDevice::SetResourceName(const MTLResource* resource, const std::string_view resourceName) const noexcept
    {
        const NSString* const label = [NSString stringWithCString: resourceName.data() encoding: NSASCIIStringEncoding];
        [((__bridge id) resource) performSelector: @selector(setLabel:) withObject: label];
    }

    /* --- GETTER METHODS --- */

    std::string_view MetalDevice::GetHardwareName() const noexcept
    {
        return { device.name.UTF8String, device.name.length };
    }

    DeviceMemoryUsage MetalDevice::GetMemoryUsage() const noexcept
    {
        return { .usedMemorySize = device.currentAllocatedSize, .budgetMemorySize = device.recommendedMaxWorkingSetSize };
    }

    DeviceLimits MetalDevice::GetLimits() const noexcept
    {
        /* === Reference: https://developer.apple.com/metal/Metal-Feature-Set-Tables.pdf === */
        return
        {
            .maxUniformBufferMemorySize = std::numeric_limits<size>::max(),
            .uniformBufferCapacity = RESOURCE_TABLE_UNIFORM_BUFFER_CAPACITY,
            .maxStorageBufferMemorySize = std::numeric_limits<size>::max(),
            .storageBufferCapacity = RESOURCE_TABLE_STORAGE_BUFFER_CAPACITY,
            .maxLineImageDimensions = [device supportsFamily: MTLGPUFamilyApple3]   ? 16384U : 8192U,
            .maxPlaneImageDimensions = [device supportsFamily: MTLGPUFamilyApple3]  ? 16384U : 8192U,
            .maxVolumeImageDimensions = [device supportsFamily: MTLGPUFamilyApple3] ? 16384U : 8192U,
            .maxCubeImageDimensions = [device supportsFamily: MTLGPUFamilyApple3]   ? 16384U : 8192U,
            .sampledImageCapacity = RESOURCE_TABLE_SAMPLED_IMAGE_CAPACITY,
            .storageImageCapacity = RESOURCE_TABLE_STORAGE_IMAGE_CAPACITY,
            .samplerCapacity = RESOURCE_TABLE_SAMPLER_CAPACITY,
            .maxFramebufferWidth = [device supportsFamily: MTLGPUFamilyApple3] ? 16384U : 8192U,
            .maxFramebufferHeight = [device supportsFamily: MTLGPUFamilyApple3] ? 16384U : 8192U,
            .maxWorkGroupSize = { [device supportsFamily: MTLGPUFamilyApple4] ? 1024U : 512U, [device supportsFamily: MTLGPUFamilyApple4] ? 1024U : 512U, [device supportsFamily: MTLGPUFamilyApple4] ? 1024U : 512U },
            .highestImageSampling = GetHighestImageSamplingSupported(),
            .highestSamplerAnisotropy = GetHighestSamplerAnisotropySupported()
        };
    }

    bool MetalDevice::IsImageFormatSupported(const ImageFormat format, const ImageUsage usage) const noexcept
    {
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

    bool MetalDevice::IsImageSamplingSupported(const ImageSampling sampling) const noexcept
    {
        return [device supportsTextureSampleCount: ImageSamplingToUInteger(sampling)];
    }

    bool MetalDevice::IsSamplerAnisotropySupported(const SamplerAnisotropy anisotropy) const noexcept
    {
        switch (anisotropy)
        {
            case SamplerAnisotropy::x1:
            case SamplerAnisotropy::x2:
            case SamplerAnisotropy::x4:
            case SamplerAnisotropy::x8:
            case SamplerAnisotropy::x16:        return true;
            default:                            break;
        }

        return false;
    }

    /* --- OPERATORS --- */

    bool MetalDevice::operator==(const MetalDevice& other) noexcept
    {
        return device.registryID == other.device.registryID;
    }

    bool MetalDevice::operator!=(const MetalDevice& other) noexcept
    {
        return !(*this == other);
    }

    /* --- DESTRUCTOR --- */

    MetalDevice::~MetalDevice() noexcept
    {
        // NOTE: Every resource of the device has been destroyed by now, and the table must go before the device itself
        resourceTable = nullptr;

        [encoderFence release];
        [semaphore release];
        [commandQueue release];
        [device release];
    }

}