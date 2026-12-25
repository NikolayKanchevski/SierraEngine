//
// Created by Nikolay Kanchevski on 7.12.23.
//

#include "MetalImage.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    MTLTextureType ImageSettingsToTextureType(const ImageType type, const u32 layerCount, const ImageSampling sampling)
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

    MTLPixelFormat ImageFormatToPixelFormat(const ImageFormat format)
    {
        using enum ImageFormat;

        switch (format)
        {
            case Undefined:                             return MTLPixelFormatInvalid;

            case R8_Int:                                return MTLPixelFormatR8Sint;
            case R8_UInt:                               return MTLPixelFormatR8Uint;
            case R8_Norm:                               return MTLPixelFormatR8Snorm;
            case R8_UNorm:                              return MTLPixelFormatR8Unorm;
            case R8_SRGB:                               return MTLPixelFormatR8Unorm_sRGB;
            case R8G8_Int:                              return MTLPixelFormatRG8Sint;
            case R8G8_UInt:                             return MTLPixelFormatRG8Uint;
            case R8G8_Norm:                             return MTLPixelFormatRG8Snorm;
            case R8G8_UNorm:                            return MTLPixelFormatRG8Unorm;
            case R8G8_SRGB:                             return MTLPixelFormatRG8Unorm_sRGB;
            case R8G8B8A8_Int:                          return MTLPixelFormatRGBA8Sint;
            case R8G8B8A8_UInt:                         return MTLPixelFormatRGBA8Uint;
            case R8G8B8A8_Norm:                         return MTLPixelFormatRGBA8Snorm;
            case R8G8B8A8_UNorm:                        return MTLPixelFormatRGBA8Unorm;
            case R8G8B8A8_SRGB:                         return MTLPixelFormatRGBA8Unorm_sRGB;

            case R16_Int:                               return MTLPixelFormatR16Sint;
            case R16_UInt:                              return MTLPixelFormatR16Uint;
            case R16_Norm:                              return MTLPixelFormatR16Snorm;
            case R16_UNorm:                             return MTLPixelFormatR16Unorm;
            case R16_Float:                             return MTLPixelFormatR16Float;
            case R16G16_Int:                            return MTLPixelFormatRG16Sint;
            case R16G16_UInt:                           return MTLPixelFormatRG16Uint;
            case R16G16_Norm:                           return MTLPixelFormatRG16Snorm;
            case R16G16_UNorm:                          return MTLPixelFormatRG16Unorm;
            case R16G16_Float:                          return MTLPixelFormatRG16Float;
            case R16G16B16A16_Int:                      return MTLPixelFormatRGBA16Sint;
            case R16G16B16A16_UInt:                     return MTLPixelFormatRGBA16Uint;
            case R16G16B16A16_Norm:                     return MTLPixelFormatRGBA16Snorm;
            case R16G16B16A16_UNorm:                    return MTLPixelFormatRGBA16Unorm;
            case R16G16B16A16_Float:                    return MTLPixelFormatRGBA16Float;

            case R32_Int:                               return MTLPixelFormatR32Sint;
            case R32_UInt:                              return MTLPixelFormatR32Uint;
            case R32_Float:                             return MTLPixelFormatR32Float;
            case R32G32_Int:                            return MTLPixelFormatRG32Sint;
            case R32G32_UInt:                           return MTLPixelFormatRG32Uint;
            case R32G32_Float:                          return MTLPixelFormatRG32Float;
            case R32G32B32A32_Int:                      return MTLPixelFormatRGBA32Sint;
            case R32G32B32A32_UInt:                     return MTLPixelFormatRGBA32Uint;
            case R32G32B32A32_Float:                    return MTLPixelFormatRGBA32Float;

            case D16_UNorm:                             return MTLPixelFormatDepth16Unorm;
            case D32_Float:                             return MTLPixelFormatDepth32Float;

            case B8G8R8A8_UNorm:                        return MTLPixelFormatBGRA8Unorm;
            case B8G8R8A8_SRGB:                         return MTLPixelFormatBGRA8Unorm_sRGB;

            case BC1_RGB_UNorm:             
            case BC1_RGBA_UNorm:                        return MTLPixelFormatBC1_RGBA;
            case BC1_RGB_SRGB:             
            case BC1_RGBA_SRGB:                         return MTLPixelFormatBC1_RGBA_sRGB;
            case BC3_RGBA_UNorm:                        return MTLPixelFormatBC3_RGBA;
            case BC3_RGBA_SRGB:                         return MTLPixelFormatBC3_RGBA_sRGB;
            case BC4_R_Norm:                            return MTLPixelFormatBC4_RSnorm;
            case BC4_R_UNorm:                           return MTLPixelFormatBC4_RUnorm;
            case BC5_RG_Norm:                           return MTLPixelFormatBC5_RGSnorm;
            case BC5_RG_UNorm:                          return MTLPixelFormatBC5_RGUnorm;
            case BC6_HDR_RGB_Float:                     return MTLPixelFormatBC6H_RGBFloat;
            case BC6_HDR_RGB_UFloat:                    return MTLPixelFormatBC6H_RGBUfloat;
            case BC7_RGB_UNorm:             
            case BC7_RGBA_UNorm:                        return MTLPixelFormatBC7_RGBAUnorm;
            case BC7_RGB_SRGB:             
            case BC7_RGBA_SRGB:                         return MTLPixelFormatBC7_RGBAUnorm_sRGB;

            case ASTC_4x4_UNorm:                        return MTLPixelFormatASTC_4x4_LDR;
            case ASTC_4x4_SRGB:                         return MTLPixelFormatASTC_4x4_sRGB;
            case ASTC_8x8_UNorm:                        return MTLPixelFormatASTC_8x8_LDR;
            case ASTC_8x8_SRGB:                         return MTLPixelFormatASTC_8x8_sRGB;

            case R8G8B8_Int:             
            case R8G8B8_UInt:             
            case R8G8B8_Norm:             
            case R8G8B8_UNorm:             
            case R8G8B8_SRGB:             
            case R16G16B16_Int:             
            case R16G16B16_UInt:             
            case R16G16B16_Norm:             
            case R16G16B16_UNorm:             
            case R16G16B16_Float:             
            case R32G32B32_Int:             
            case R32G32B32_UInt:             
            case R32G32B32_Float:             
            case R64_Int:             
            case R64_UInt:             
            case R64_Float:             
            case R64G64_Int:             
            case R64G64_UInt:             
            case R64G64_Float:             
            case R64G64B64_Int:             
            case R64G64B64_UInt:             
            case R64G64B64_Float:             
            case R64G64B64A64_Int:             
            case R64G64B64A64_UInt:             
            case R64G64B64A64_Float:                    return MTLPixelFormatInvalid;
        }

        std::unreachable();
    }

    MTLTextureUsage ImageUsageToTextureUsage(const ImageUsage usage)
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

    NSUInteger ImageSamplingToUInteger(const ImageSampling sampling)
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

        std::unreachable();
    }

    MTLTextureSwizzleChannels ImageSwizzlingToTextureSwizzleChannels(const ImageSwizzling swizzling)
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
                case ImageChannelSwizzling::Identity:   break;
            }

            std::unreachable();
        };

        return MTLTextureSwizzleChannelsMake(
            swizzling.r == ImageChannelSwizzling::Identity ? MTLTextureSwizzleRed : NonIdentityImageComponentSwizzleToTextureSwizzle(swizzling.r),
            swizzling.g == ImageChannelSwizzling::Identity ? MTLTextureSwizzleGreen : NonIdentityImageComponentSwizzleToTextureSwizzle(swizzling.g),
            swizzling.b == ImageChannelSwizzling::Identity ? MTLTextureSwizzleBlue : NonIdentityImageComponentSwizzleToTextureSwizzle(swizzling.b),
            swizzling.a == ImageChannelSwizzling::Identity ? MTLTextureSwizzleAlpha : NonIdentityImageComponentSwizzleToTextureSwizzle(swizzling.a)
        );
    }

    MTLStorageMode ImageMemoryLocationToStorageMode(const ImageMemoryLocation memoryLocation)
    {
        switch (memoryLocation)
        {
            case ImageMemoryLocation::Host:        return MTLStorageModeShared;
            case ImageMemoryLocation::Device:      return MTLStorageModePrivate;
        }

        std::unreachable();
    }

    MTLCPUCacheMode ImageMemoryLocationToCPUCacheMode(const ImageMemoryLocation memoryLocation)
    {
        switch (memoryLocation)
        {
            case ImageMemoryLocation::Host:        return MTLCPUCacheModeDefaultCache;
            case ImageMemoryLocation::Device:      return MTLCPUCacheModeWriteCombined;
        }

        std::unreachable();
    }

    /* --- CONSTRUCTORS --- */

    DeviceResult MetalDevice::CreateImage(const ImageCreateInfo& createInfo, std::unique_ptr<Image>& outImage) const
    {
        if (const DeviceResult result = Device::CreateImage(createInfo, outImage); result != DeviceResult::Success)
            return result;

        std::unique_ptr<MetalImage> image(new MetalImage());
        image->name = createInfo.name;
        image->device = this;
        image->format = createInfo.format;
        image->type = createInfo.type;
        image->usage = createInfo.usage;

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
        [textureDescriptor setStorageMode: /* createInfo.usage & ImageUsage::TransientAttachment ? MTLStorageModeMemoryless : */ ImageMemoryLocationToStorageMode(createInfo.memoryLocation)]; // TODO: Figure out a way to handle memoryless attachments
        [textureDescriptor setCpuCacheMode: ImageMemoryLocationToCPUCacheMode(createInfo.memoryLocation)];
        [textureDescriptor setHazardTrackingMode: MTLHazardTrackingModeUntracked];

        // Allocate texture
        image->texture = [GetMetalDevice() newTextureWithDescriptor: textureDescriptor];
        [textureDescriptor release];

        if (image->texture == nil)
        {
            SR_ERROR("Could not create image [{0}] on device [{1}]", createInfo.name, GetName());
            return DeviceResult::InsufficientVRAM;
        }
        SetResourceName(image->texture, createInfo.name);

        // Shaders store to cube images as 2D arrays of their faces (see Sierra.slang), which the type of texture they are registered with must match
        if (createInfo.type == ImageType::Cube && createInfo.usage & ImageUsage::Storage)
        {
            image->storageTexture = [image->texture newTextureViewWithPixelFormat: image->texture.pixelFormat textureType: MTLTextureType2DArray levels: NSMakeRange(0, createInfo.levelCount) slices: NSMakeRange(0, createInfo.layerCount)];
            if (image->storageTexture == nil)
            {
                SR_ERROR("Could not create storage view of image [{0}] on device [{1}]", createInfo.name, GetName());
                return DeviceResult::InsufficientVRAM;
            }
            SetResourceName(image->storageTexture, SR_FORMAT("Storage view of image [{0}]", createInfo.name));
        }

        // Make image accessible from shaders, for whichever of its usages they can access it with
        if (createInfo.usage & (ImageUsage::Sample | ImageUsage::Storage))
        {
            const id<MTLTexture> storageTexture = image->storageTexture != nil ? image->storageTexture : image->texture;
            image->resourceID = GetResourceTable().AddImage(createInfo.usage & ImageUsage::Sample ? image->texture : nil, createInfo.usage & ImageUsage::Storage ? storageTexture : nil);
        }

        outImage = std::move(image);
        return DeviceResult::Success;
    }

    MetalImage::MetalImage(const MetalDevice& device, const id<MTLTexture> texture, const ImageCreateInfo& createInfo)
        : MetalResource(createInfo.name), device(&device), texture(texture), format(createInfo.format), type(createInfo.type), usage(createInfo.usage)
    {
        device.SetResourceName(texture, createInfo.name);
    }

    /* --- GETTER METHODS --- */

    std::string_view MetalImage::GetName() const
    {
        return { texture.label.UTF8String, texture.label.length };
    }

    Dimensions3D MetalImage::GetDimensions() const
    {
        return { static_cast<u32>(texture.width), static_cast<u32>(texture.height), static_cast<u32>(texture.depth) };
    }

    ImageFormat MetalImage::GetFormat() const
    {
        return format;
    }

    u32 MetalImage::GetLevelCount() const
    {
        return static_cast<u32>(texture.mipmapLevelCount);
    }

    u32 MetalImage::GetLayerCount() const
    {
        // Cube textures count each of their six faces as a single array element
        const bool cube = texture.textureType == MTLTextureTypeCube || texture.textureType == MTLTextureTypeCubeArray;
        return static_cast<u32>(texture.arrayLength) * (cube ? 6 : 1);
    }

    ImageSampling MetalImage::GetSampling() const
    {
        return static_cast<ImageSampling>(glm::log2(texture.sampleCount));
    }

    /* --- DESTRUCTOR --- */

    MetalImage::~MetalImage()
    {
        // NOTE: Images are only destroyed once the GPU is done with them (see DestructionScheduler), so their slots can be reused right away
        if (resourceID.has_value()) device->GetResourceTable().RemoveImage(*resourceID);

        if (storageTexture != nil) [storageTexture release];
        if (texture != nil) [texture release];
    }

}
