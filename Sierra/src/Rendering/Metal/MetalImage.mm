//
// Created by Nikolay Kanchevski on 7.12.23.
//

#include "MetalImage.h"

#include "../DeviceErrors.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    MTLTextureType ImageSettingsToTextureType(const ImageType type, const uint32 layerCount, const ImageSampling sampling) noexcept
    {
        switch (type)
        {
            case ImageType::Line:           return layerCount == 1 ? MTLTextureType1D : MTLTextureType1DArray;
            case ImageType::Plane:          return layerCount == 1 ? (sampling == ImageSampling::x1 ? MTLTextureType2D : MTLTextureType2DMultisample) : (sampling == ImageSampling::x1 ? MTLTextureType2DArray : MTLTextureType2DMultisampleArray);
            case ImageType::Volume:         return MTLTextureType3D;
            case ImageType::Cube:           return (layerCount / 6) == 1 ? MTLTextureTypeCube : MTLTextureTypeCubeArray;
        }

        return MTLTextureType2D;
    }

    MTLPixelFormat ImageFormatToPixelFormat(const ImageFormat format) noexcept
    {
        switch (format)
        {
            case ImageFormat::Undefined:                return MTLPixelFormatInvalid;

            case ImageFormat::R8_Int:                   return MTLPixelFormatR8Sint;
            case ImageFormat::R8_UInt:                  return MTLPixelFormatR8Uint;
            case ImageFormat::R8_Norm:                  return MTLPixelFormatR8Snorm;
            case ImageFormat::R8_UNorm:                 return MTLPixelFormatR8Unorm;
            case ImageFormat::R8_SRGB:                  return MTLPixelFormatR8Unorm_sRGB;
            case ImageFormat::R8G8_Int:                 return MTLPixelFormatRG8Sint;
            case ImageFormat::R8G8_UInt:                return MTLPixelFormatRG8Uint;
            case ImageFormat::R8G8_Norm:                return MTLPixelFormatRG8Snorm;
            case ImageFormat::R8G8_UNorm:               return MTLPixelFormatRG8Unorm;
            case ImageFormat::R8G8_SRGB:                return MTLPixelFormatRG8Unorm_sRGB;
            case ImageFormat::R8G8B8A8_Int:             return MTLPixelFormatRGBA8Sint;
            case ImageFormat::R8G8B8A8_UInt:            return MTLPixelFormatRGBA8Uint;
            case ImageFormat::R8G8B8A8_Norm:            return MTLPixelFormatRGBA8Snorm;
            case ImageFormat::R8G8B8A8_UNorm:           return MTLPixelFormatRGBA8Unorm;
            case ImageFormat::R8G8B8A8_SRGB:            return MTLPixelFormatRGBA8Unorm_sRGB;

            case ImageFormat::R16_Int:                  return MTLPixelFormatR16Sint;
            case ImageFormat::R16_UInt:                 return MTLPixelFormatR16Uint;
            case ImageFormat::R16_Norm:                 return MTLPixelFormatR16Snorm;
            case ImageFormat::R16_UNorm:                return MTLPixelFormatR16Unorm;
            case ImageFormat::R16_Float:                return MTLPixelFormatR16Float;
            case ImageFormat::R16G16_Int:               return MTLPixelFormatRG16Sint;
            case ImageFormat::R16G16_UInt:              return MTLPixelFormatRG16Uint;
            case ImageFormat::R16G16_Norm:              return MTLPixelFormatRG16Snorm;
            case ImageFormat::R16G16_UNorm:             return MTLPixelFormatRG16Unorm;
            case ImageFormat::R16G16_Float:             return MTLPixelFormatRG16Float;
            case ImageFormat::R16G16B16A16_Int:         return MTLPixelFormatRGBA16Sint;
            case ImageFormat::R16G16B16A16_UInt:        return MTLPixelFormatRGBA16Uint;
            case ImageFormat::R16G16B16A16_Norm:        return MTLPixelFormatRGBA16Snorm;
            case ImageFormat::R16G16B16A16_UNorm:       return MTLPixelFormatRGBA16Unorm;
            case ImageFormat::R16G16B16A16_Float:       return MTLPixelFormatRGBA16Float;

            case ImageFormat::R32_Int:                  return MTLPixelFormatR32Sint;
            case ImageFormat::R32_UInt:                 return MTLPixelFormatR32Uint;
            case ImageFormat::R32_Float:                return MTLPixelFormatR32Float;
            case ImageFormat::R32G32_Int:               return MTLPixelFormatRG32Sint;
            case ImageFormat::R32G32_UInt:              return MTLPixelFormatRG32Uint;
            case ImageFormat::R32G32_Float:             return MTLPixelFormatRG32Float;
            case ImageFormat::R32G32B32A32_Int:         return MTLPixelFormatRGBA32Sint;
            case ImageFormat::R32G32B32A32_UInt:        return MTLPixelFormatRGBA32Uint;
            case ImageFormat::R32G32B32A32_Float:       return MTLPixelFormatRGBA32Float;

            case ImageFormat::D16_UNorm:                return MTLPixelFormatDepth16Unorm;
            case ImageFormat::D32_Float:                return MTLPixelFormatDepth32Float;

            case ImageFormat::B8G8R8A8_UNorm:           return MTLPixelFormatBGRA8Unorm;
            case ImageFormat::B8G8R8A8_SRGB:            return MTLPixelFormatBGRA8Unorm_sRGB;

            case ImageFormat::BC1_RGB_UNorm:
            case ImageFormat::BC1_RGBA_UNorm:           return MTLPixelFormatBC1_RGBA;
            case ImageFormat::BC1_RGB_SRGB:
            case ImageFormat::BC1_RGBA_SRGB:            return MTLPixelFormatBC1_RGBA_sRGB;
            case ImageFormat::BC3_RGBA_UNorm:           return MTLPixelFormatBC3_RGBA;
            case ImageFormat::BC3_RGBA_SRGB:            return MTLPixelFormatBC3_RGBA_sRGB;
            case ImageFormat::BC4_R_Norm:               return MTLPixelFormatBC4_RSnorm;
            case ImageFormat::BC4_R_UNorm:              return MTLPixelFormatBC4_RUnorm;
            case ImageFormat::BC5_RG_Norm:              return MTLPixelFormatBC5_RGSnorm;
            case ImageFormat::BC5_RG_UNorm:             return MTLPixelFormatBC5_RGUnorm;
            case ImageFormat::BC6_HDR_RGB_Float:        return MTLPixelFormatBC6H_RGBFloat;
            case ImageFormat::BC6_HDR_RGB_UFloat:       return MTLPixelFormatBC6H_RGBUfloat;
            case ImageFormat::BC7_RGB_UNorm:
            case ImageFormat::BC7_RGBA_UNorm:           return MTLPixelFormatBC7_RGBAUnorm;
            case ImageFormat::BC7_RGB_SRGB:
            case ImageFormat::BC7_RGBA_SRGB:            return MTLPixelFormatBC7_RGBAUnorm_sRGB;

            case ImageFormat::ASTC_4x4_UNorm:           return MTLPixelFormatASTC_4x4_LDR;
            case ImageFormat::ASTC_4x4_SRGB:            return MTLPixelFormatASTC_4x4_sRGB;
            case ImageFormat::ASTC_8x8_UNorm:           return MTLPixelFormatASTC_8x8_LDR;
            case ImageFormat::ASTC_8x8_SRGB:            return MTLPixelFormatASTC_8x8_sRGB;

            case ImageFormat::R8G8B8_Int:
            case ImageFormat::R8G8B8_UInt:
            case ImageFormat::R8G8B8_Norm:
            case ImageFormat::R8G8B8_UNorm:
            case ImageFormat::R8G8B8_SRGB:
            case ImageFormat::R16G16B16_Int:
            case ImageFormat::R16G16B16_UInt:
            case ImageFormat::R16G16B16_Norm:
            case ImageFormat::R16G16B16_UNorm:
            case ImageFormat::R16G16B16_Float:
            case ImageFormat::R32G32B32_Int:
            case ImageFormat::R32G32B32_UInt:
            case ImageFormat::R32G32B32_Float:
            case ImageFormat::R64_Int:
            case ImageFormat::R64_UInt:
            case ImageFormat::R64_Float:
            case ImageFormat::R64G64_Int:
            case ImageFormat::R64G64_UInt:
            case ImageFormat::R64G64_Float:
            case ImageFormat::R64G64B64_Int:
            case ImageFormat::R64G64B64_UInt:
            case ImageFormat::R64G64B64_Float:
            case ImageFormat::R64G64B64A64_Int:
            case ImageFormat::R64G64B64A64_UInt:
            case ImageFormat::R64G64B64A64_Float:       return MTLPixelFormatInvalid;
        }

        return MTLPixelFormatInvalid;
    }

    MTLTextureUsage ImageUsageToTextureUsage(const ImageUsage usage) noexcept
    {
        MTLTextureUsage usageFlags = MTLTextureUsageUnknown;
        if (usage & ImageUsage::SourceMemory)           usageFlags |= MTLTextureUsageUnknown;
        if (usage & ImageUsage::DestinationMemory)      usageFlags |= MTLTextureUsageUnknown;
        if (usage & ImageUsage::Storage)                usageFlags |= MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
        if (usage & ImageUsage::Sample)                 usageFlags |= MTLTextureUsageShaderRead;
        if (usage & ImageUsage::InputAttachment)        usageFlags |= MTLTextureUsageShaderRead; // Metal renders every subpass separately, so inputs are read as plain textures
        if (usage & ImageUsage::ColorAttachment ||
            usage & ImageUsage::DepthAttachment ||
            usage & ImageUsage::InputAttachment ||
            usage & ImageUsage::TransientAttachment)    usageFlags |= MTLTextureUsageRenderTarget;
        return usageFlags;
    }

    NSUInteger ImageSamplingToUInteger(const ImageSampling sampling) noexcept
    {
        switch (sampling)
        {
            case ImageSampling::x1:         return 1;
            case ImageSampling::x2:         return 2;
            case ImageSampling::x4:         return 4;
            case ImageSampling::x8:         return 8;
            case ImageSampling::x16:        return 16;
            case ImageSampling::x32:        return 32;
            case ImageSampling::x64:        return 64;
        }

        return 1;
    }

    MTLTextureSwizzleChannels ImageSwizzlingToTextureSwizzleChannels(const ImageSwizzling swizzling) noexcept
    {
        constexpr auto NonIdentityImageComponentSwizzleToTextureSwizzle = [](const ImageChannelSwizzling componentSwizzle) -> MTLTextureSwizzle
        {
            switch (componentSwizzle)
            {
                case ImageChannelSwizzling::Zero:       return MTLTextureSwizzleZero;
                case ImageChannelSwizzling::One:        return MTLTextureSwizzleOne;
                case ImageChannelSwizzling::Red:        return MTLTextureSwizzleRed;
                case ImageChannelSwizzling::Green:      return MTLTextureSwizzleGreen;
                case ImageChannelSwizzling::Blue:       return MTLTextureSwizzleBlue;
                case ImageChannelSwizzling::Alpha:      return MTLTextureSwizzleAlpha;
                default:                                break;
            }

            return MTLTextureSwizzleZero;
        };

        return MTLTextureSwizzleChannelsMake(
            swizzling.r == ImageChannelSwizzling::Identity ? MTLTextureSwizzleRed : NonIdentityImageComponentSwizzleToTextureSwizzle(swizzling.r),
            swizzling.g == ImageChannelSwizzling::Identity ? MTLTextureSwizzleGreen : NonIdentityImageComponentSwizzleToTextureSwizzle(swizzling.g),
            swizzling.b == ImageChannelSwizzling::Identity ? MTLTextureSwizzleBlue : NonIdentityImageComponentSwizzleToTextureSwizzle(swizzling.b),
            swizzling.a == ImageChannelSwizzling::Identity ? MTLTextureSwizzleAlpha : NonIdentityImageComponentSwizzleToTextureSwizzle(swizzling.a)
        );
    }

    MTLStorageMode ImageMemoryLocationToStorageMode(const ImageMemoryLocation memoryLocation) noexcept
    {
        switch (memoryLocation)
        {
            case ImageMemoryLocation::RAM:      return MTLStorageModeShared;
            case ImageMemoryLocation::VRAM:      return MTLStorageModePrivate;
        }

        return MTLStorageModeShared;
    }

    MTLCPUCacheMode ImageMemoryLocationToCPUCacheMode(const ImageMemoryLocation memoryLocation) noexcept
    {
        switch (memoryLocation)
        {
            case ImageMemoryLocation::RAM:      return MTLCPUCacheModeDefaultCache;
            case ImageMemoryLocation::VRAM:      return MTLCPUCacheModeWriteCombined;
        }

        return MTLCPUCacheModeDefaultCache;
    }

    /* --- CONSTRUCTORS --- */

    MetalImage::MetalImage(const MetalDevice& device, const ImageCreateInfo& createInfo)
        : MetalResource(createInfo.name), Image(createInfo), device(&device), format(createInfo.format)
    {
        SR_THROW_IF(createInfo.type == ImageType::Line && createInfo.dimensions.width > device.GetLimits().maxLineImageDimensions, ValueOutOfRangeError(SR_FORMAT("Cannot create image [{0}], as specified width is greater than device [{1}]'s max line image dimensions", createInfo.name, device.GetName()), createInfo.dimensions.width, uint32(0), device.GetLimits().maxLineImageDimensions));
        SR_THROW_IF(createInfo.type == ImageType::Line && createInfo.dimensions.height > device.GetLimits().maxLineImageDimensions, ValueOutOfRangeError(SR_FORMAT("Cannot create image [{0}], as specified height is greater than device [{1}]'s max line image dimensions", createInfo.name, device.GetName()), createInfo.dimensions.height, uint32(0), device.GetLimits().maxLineImageDimensions));
        SR_THROW_IF(createInfo.type == ImageType::Line && createInfo.dimensions.depth > device.GetLimits().maxLineImageDimensions, ValueOutOfRangeError(SR_FORMAT("Cannot create image [{0}], as specified depth is greater than device [{1}]'s max line image dimensions", createInfo.name, device.GetName()), createInfo.dimensions.depth, uint32(0), device.GetLimits().maxLineImageDimensions));

        SR_THROW_IF(createInfo.type == ImageType::Plane && createInfo.dimensions.width > device.GetLimits().maxPlaneImageDimensions, ValueOutOfRangeError(SR_FORMAT("Cannot create image [{0}], as specified width is greater than device [{1}]'s max plane image dimensions", createInfo.name, device.GetName()), createInfo.dimensions.width, uint32(0), device.GetLimits().maxPlaneImageDimensions));
        SR_THROW_IF(createInfo.type == ImageType::Plane && createInfo.dimensions.height > device.GetLimits().maxPlaneImageDimensions, ValueOutOfRangeError(SR_FORMAT("Cannot create image [{0}], as specified height is greater than device [{1}]'s max plane image dimensions", createInfo.name, device.GetName()), createInfo.dimensions.height, uint32(0), device.GetLimits().maxPlaneImageDimensions));
        SR_THROW_IF(createInfo.type == ImageType::Plane && createInfo.dimensions.depth > device.GetLimits().maxPlaneImageDimensions, ValueOutOfRangeError(SR_FORMAT("Cannot create image [{0}], as specified depth is greater than device [{1}]'s max plane image dimensions", createInfo.name, device.GetName()), createInfo.dimensions.depth, uint32(0), device.GetLimits().maxPlaneImageDimensions));

        SR_THROW_IF(createInfo.type == ImageType::Volume && createInfo.dimensions.width > device.GetLimits().maxVolumeImageDimensions, ValueOutOfRangeError(SR_FORMAT("Cannot create image [{0}], as specified width is greater than device [{1}]'s max volume image dimensions", createInfo.name, device.GetName()), createInfo.dimensions.width, uint32(0), device.GetLimits().maxVolumeImageDimensions));
        SR_THROW_IF(createInfo.type == ImageType::Volume && createInfo.dimensions.height > device.GetLimits().maxVolumeImageDimensions, ValueOutOfRangeError(SR_FORMAT("Cannot create image [{0}], as specified height is greater than device [{1}]'s max volume image dimensions", createInfo.name, device.GetName()), createInfo.dimensions.height, uint32(0), device.GetLimits().maxVolumeImageDimensions));
        SR_THROW_IF(createInfo.type == ImageType::Volume && createInfo.dimensions.depth > device.GetLimits().maxVolumeImageDimensions, ValueOutOfRangeError(SR_FORMAT("Cannot create image [{0}], as specified depth is greater than device [{1}]'s max volume image dimensions", createInfo.name, device.GetName()), createInfo.dimensions.depth, uint32(0), device.GetLimits().maxVolumeImageDimensions));

        SR_THROW_IF(createInfo.type == ImageType::Cube && createInfo.dimensions.width > device.GetLimits().maxCubeImageDimensions, ValueOutOfRangeError(SR_FORMAT("Cannot create image [{0}], as specified width is greater than device [{1}]'s max cube image dimensions", createInfo.name, device.GetName()), createInfo.dimensions.width, uint32(0), device.GetLimits().maxCubeImageDimensions));
        SR_THROW_IF(createInfo.type == ImageType::Cube && createInfo.dimensions.height > device.GetLimits().maxCubeImageDimensions, ValueOutOfRangeError(SR_FORMAT("Cannot create image [{0}], as specified height is greater than device [{1}]'s max cube image dimensions", createInfo.name, device.GetName()), createInfo.dimensions.height, uint32(0), device.GetLimits().maxCubeImageDimensions));
        SR_THROW_IF(createInfo.type == ImageType::Cube && createInfo.dimensions.depth > device.GetLimits().maxCubeImageDimensions, ValueOutOfRangeError(SR_FORMAT("Cannot create image [{0}], as specified depth is greater than device [{1}]'s max cube image dimensions", createInfo.name, device.GetName()), createInfo.dimensions.depth, uint32(0), device.GetLimits().maxCubeImageDimensions));

        SR_THROW_IF(!device.IsImageFormatSupported(createInfo.format, createInfo.usage), UnsupportedFeatureError(SR_FORMAT("Device [{0}] cannot create image [{1}] with unsupported format - use Device::IsImageFormatSupported() to query support", device.GetName(), createInfo.name)));
        SR_THROW_IF(!device.IsImageSamplingSupported(createInfo.sampling), UnsupportedFeatureError(SR_FORMAT("Device [{0}] cannot create image [{1}] with unsupported sampling - use Device::IsImageSamplingSupported() to query support", device.GetName(), createInfo.name)));

        // Set up texture descriptor
        MTLTextureDescriptor* const textureDescriptor = [[MTLTextureDescriptor alloc] init];
        [textureDescriptor setTextureType: ImageSettingsToTextureType(createInfo.type, createInfo.layerCount, createInfo.sampling)];
        [textureDescriptor setWidth: createInfo.dimensions.width];
        [textureDescriptor setHeight: createInfo.dimensions.height];
        [textureDescriptor setDepth: createInfo.dimensions.depth];
        [textureDescriptor setMipmapLevelCount: createInfo.levelCount];
        [textureDescriptor setArrayLength: createInfo.type != ImageType::Cube ? createInfo.layerCount : (createInfo.layerCount / 6)];
        [textureDescriptor setPixelFormat: ImageFormatToPixelFormat(createInfo.format)];
        [textureDescriptor setUsage: ImageUsageToTextureUsage(createInfo.usage)];
        [textureDescriptor setSampleCount: ImageSamplingToUInteger(createInfo.sampling)];
        [textureDescriptor setSwizzle: ImageSwizzlingToTextureSwizzleChannels(createInfo.swizzling)];
        [textureDescriptor setStorageMode: createInfo.usage & ImageUsage::TransientAttachment ? MTLStorageModeMemoryless : ImageMemoryLocationToStorageMode(createInfo.memoryLocation)];
        [textureDescriptor setCpuCacheMode: ImageMemoryLocationToCPUCacheMode(createInfo.memoryLocation)];
        [textureDescriptor setHazardTrackingMode: MTLHazardTrackingModeUntracked];

        // Allocate texture
        texture = [device.GetMetalDevice() newTextureWithDescriptor: textureDescriptor];
        SR_THROW_IF(texture == nil, UnknownDeviceError(SR_FORMAT("Could not create image [{0}]", createInfo.name)));
        device.SetResourceName(texture, createInfo.name);

        [textureDescriptor release];

        // Make image accessible from shaders, for whichever of its usages they can access it with
        if (createInfo.usage & ImageUsage::Sample) sampledImageID = device.GetResourceTable().AddSampledImage(texture);
        if (createInfo.usage & ImageUsage::Storage) storageImageID = device.GetResourceTable().AddStorageImage(texture);
    }

    MetalImage::MetalImage(const MetalDevice& device, const id<MTLTexture> texture, const ImageCreateInfo& createInfo)
        : MetalResource(createInfo.name), Image(createInfo), texture(texture), device(&device), format(createInfo.format)
    {
        SR_THROW_IF(texture == nil, InvalidValueError(SR_FORMAT("Cannot create image [{0}], as specified texture must not be nil", createInfo.name)));
        device.SetResourceName(texture, createInfo.name);
    }

    /* --- GETTER METHODS --- */

    std::string_view MetalImage::GetName() const noexcept
    {
        return { texture.label.UTF8String, texture.label.length };
    }

    Dimensions3D MetalImage::GetDimensions() const noexcept
    {
        return { static_cast<uint32>(texture.width), static_cast<uint32>(texture.height), static_cast<uint32>(texture.depth) };
    }

    ImageFormat MetalImage::GetFormat() const noexcept
    {
        return format;
    }

    uint32 MetalImage::GetLevelCount() const noexcept
    {
        return static_cast<uint32>(texture.mipmapLevelCount);
    }

    uint32 MetalImage::GetLayerCount() const noexcept
    {
        // Cube textures count each of their six faces as a single array element
        const bool cube = texture.textureType == MTLTextureTypeCube || texture.textureType == MTLTextureTypeCubeArray;
        return static_cast<uint32>(texture.arrayLength) * (cube ? 6 : 1);
    }

    ImageSampling MetalImage::GetSampling() const noexcept
    {
        return static_cast<ImageSampling>(glm::log2(texture.sampleCount));
    }

    /* --- DESTRUCTOR --- */

    MetalImage::~MetalImage() noexcept
    {
        // NOTE: Images are only destroyed once the GPU is done with them (see DestructionScheduler), so their slots can be reused right away
        if (sampledImageID.has_value()) device->GetResourceTable().RemoveSampledImage(*sampledImageID);
        if (storageImageID.has_value()) device->GetResourceTable().RemoveStorageImage(*storageImageID);

        if (texture != nil) [texture release];
    }

}
