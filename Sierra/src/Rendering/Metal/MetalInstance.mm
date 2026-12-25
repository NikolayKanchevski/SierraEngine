//
// Created by Nikolay Kanchevski on 21.11.23.
//

#include "MetalInstance.h"

#include "MetalImage.h"
#include "MetalResourceTable.h"

namespace Sierra
{

    namespace
    {
        [[nodiscard]] DeviceFeatures GetSupportedFeatures(const id<MTLDevice> device)
        {
            /* === Reference: https://developer.apple.com/metal/Metal-Feature-Set-Tables.pdf === */
            DeviceFeatures features = DeviceFeatures::WireframeShading;
            if ([device supportsCounterSampling: MTLCounterSamplingPointAtStageBoundary]) features |= DeviceFeatures::TimestampQueries;
            return features;
        }

        [[nodiscard]] DeviceLimits GetLimits(const id<MTLDevice> device)
        {
            /* === Reference: https://developer.apple.com/metal/Metal-Feature-Set-Tables.pdf === */
            return
            {
                .uniformBufferCapacity = MetalResourceTable::UNIFORM_BUFFER_CAPACITY,
                .maxStorageBufferMemorySize = std::numeric_limits<size>::max(),
                .storageBufferCapacity = MetalResourceTable::STORAGE_BUFFER_CAPACITY,
                .maxLineImageDimensions = [device supportsFamily: MTLGPUFamilyApple3]   ? 16384U : 8192U,
                .maxPlaneImageDimensions = [device supportsFamily: MTLGPUFamilyApple3]  ? 16384U : 8192U,
                .maxVolumeImageDimensions = [device supportsFamily: MTLGPUFamilyApple3] ? 16384U : 8192U,
                .maxCubeImageDimensions = [device supportsFamily: MTLGPUFamilyApple3]   ? 16384U : 8192U,
                .sampledImageCapacity = MetalResourceTable::SAMPLED_IMAGE_CAPACITY,
                .storageImageCapacity = MetalResourceTable::STORAGE_IMAGE_CAPACITY,
                .samplerCapacity = MetalResourceTable::SAMPLER_CAPACITY,
                .maxFramebufferWidth = [device supportsFamily: MTLGPUFamilyApple3] ? 16384U : 8192U,
                .maxFramebufferHeight = [device supportsFamily: MTLGPUFamilyApple3] ? 16384U : 8192U,
                .maxDrawIndirectCount = std::numeric_limits<u32>::max(), // NOTE: Indirect draws are issued one by one, so any count is accepted
                .maxWorkGroupSize = { [device supportsFamily: MTLGPUFamilyApple4] ? 1024U : 512U, [device supportsFamily: MTLGPUFamilyApple4] ? 1024U : 512U, [device supportsFamily: MTLGPUFamilyApple4] ? 1024U : 512U },
                .maxWorkGroupCount = { std::numeric_limits<u32>::max(), std::numeric_limits<u32>::max(), std::numeric_limits<u32>::max() }, // Metal limits only the total thread count of a grid, which is beyond what a u32 can express
                .highestImageSampling = [device]() -> ImageSampling
                {
                    for (const ImageSampling sampling : { ImageSampling::x64, ImageSampling::x32, ImageSampling::x16, ImageSampling::x8, ImageSampling::x4, ImageSampling::x2 })
                    {
                        if ([device supportsTextureSampleCount: ImageSamplingToUInteger(sampling)]) return sampling;
                    }
                    return ImageSampling::x1;
                }(),
                .highestSamplerAnisotropy = SamplerAnisotropy::x16
            };
        }

        [[nodiscard]] MetalDeviceDescription GetDeviceDescription(const id<MTLDevice> device)
        {
            return
            {
                .name = device.name.UTF8String,
                .driverVersion = Version({
                    static_cast<u8>(NSProcessInfo.processInfo.operatingSystemVersion.majorVersion),
                    static_cast<u8>(NSProcessInfo.processInfo.operatingSystemVersion.minorVersion),
                    static_cast<u8>(NSProcessInfo.processInfo.operatingSystemVersion.patchVersion)
                }),
                .type = device.hasUnifiedMemory ? DeviceType::Integrated : DeviceType::Discrete,
                .limits = GetLimits(device),
                .deviceLocalMemorySize = device.recommendedMaxWorkingSetSize,
                .supportsRequiredFeatures = device.argumentBuffersSupport == MTLArgumentBuffersTier2,
                .supportedFeatures = GetSupportedFeatures(device),
                .device = [device retain]
            };
        }
    }

    /* --- CONSTRUCTORS --- */

    MetalInstance::MetalInstance(const RenderingInstanceCreateInfo& createInfo)
        : RenderingInstance(createInfo), MetalResource(createInfo.name)
    {
        // NOTE: Metal reads these as devices are first retrieved, so they are set before that
        #if SR_ENABLE_VALIDATION
            setenv("MTL_DEBUG_LAYER", "1", true);
            setenv("MTL_DEBUG_LAYER_ERROR_MODE", "assert", true);
            setenv("MTL_DEBUG_LAYER_VALIDATE_LOAD_ACTIONS", "1", true);
            setenv("MTL_DEBUG_LAYER_VALIDATE_STORE_ACTIONS", "1", true);
            setenv("MTL_DEBUG_LAYER_VALIDATE_UNRETAINED_RESOURCES", "0x4", true);
            setenv("MTL_SHADER_VALIDATION", "1", true);
            // setenv("MTL_HUD_ENABLED", "1", true);
        #endif

        /* === Reference: https://support.apple.com/en-us/102894 === */
        const u32 systemVersionMajor = NSProcessInfo.processInfo.operatingSystemVersion.majorVersion;
        const u32 systemVersionMinor = NSProcessInfo.processInfo.operatingSystemVersion.minorVersion;
        #if SR_PLATFORM_macOS
            if (systemVersionMajor >= 13 && systemVersionMinor >= 0)       metalVersion = Version({ 3, 0, 0 });
            else if (systemVersionMajor >= 10 && systemVersionMinor >= 11) metalVersion = Version({ 2, 0, 0 });
            else                                                           metalVersion = Version({ 1, 0, 0 });
        #elif SR_PLATFORM_iOS
            if (systemVersionMajor >= 16) metalVersion = Version({ 3, 0, 0 });
            else                          metalVersion = Version({ 2, 0, 0 });
        #endif

        // Load every device (the array owns the devices it returns, so each description retains its own)
        #if SR_PLATFORM_macOS
            NSArray<id<MTLDevice>>* const devices = MTLCopyAllDevices();
            deviceDescriptions.reserve(devices.count);
            for (const id<MTLDevice> device : devices) deviceDescriptions.emplace_back(GetDeviceDescription(device));
            [devices release];
        #else
            const id<MTLDevice> device = MTLCreateSystemDefaultDevice();
            if (device != nil) deviceDescriptions.emplace_back(GetDeviceDescription(device));
            [device release];
        #endif
    }

    /* --- DESTRUCTOR --- */

    MetalInstance::~MetalInstance()
    {
        for (const MetalDeviceDescription& description : deviceDescriptions) [description.device release];
    }

}
