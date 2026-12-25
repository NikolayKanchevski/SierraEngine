//
// Created by Nikolay Kanchevski on 6.12.23.
//

#include "Image.h"

#include "Device.h"

namespace Sierra
{

    namespace
    {
        [[nodiscard]] std::string_view ImageTypeToString(const ImageType type)
        {
            switch (type)
            {
                case ImageType::Line:       return "ImageType::Line";
                case ImageType::Plane:      return "ImageType::Plane";
                case ImageType::Volume:     return "ImageType::Volume";
                case ImageType::Cube:       return "ImageType::Cube";
            }

            std::unreachable();
        }
    }

    bool IsImageFormatDepth(const ImageFormat format)
    {
        return format == ImageFormat::D16_UNorm || format == ImageFormat::D32_Float;
    }

    bool IsImageFormatFloatingPoint(const ImageFormat format)
    {
        using enum ImageFormat;

        switch (format)
        {
            case R16_Float:             
            case R16G16_Float:             
            case R16G16B16_Float:             
            case R16G16B16A16_Float:             
            case R32_Float:             
            case R32G32_Float:             
            case R32G32B32_Float:             
            case R32G32B32A32_Float:             
            case R64_Float:             
            case R64G64_Float:             
            case R64G64B64_Float:             
            case R64G64B64A64_Float:             
            case D32_Float:             
            case BC6_HDR_RGB_Float:             
            case BC6_HDR_RGB_UFloat:                  return true;
            default:                                  break;
        }

        return false;
    }

    bool IsImageFormatUnsignedInteger(const ImageFormat format)
    {
        using enum ImageFormat;

        switch (format)
        {
            case R8_UInt:
            case R8G8_UInt:
            case R8G8B8_UInt:
            case R8G8B8A8_UInt:
            case R16_UInt:
            case R16G16_UInt:
            case R16G16B16_UInt:
            case R16G16B16A16_UInt:
            case R32_UInt:
            case R32G32_UInt:
            case R32G32B32_UInt:
            case R32G32B32A32_UInt:                     return true;
            default:                                    break;
        }

        return false;
    }

    bool IsImageFormatSignedInteger(const ImageFormat format)
    {
        using enum ImageFormat;

        switch (format)
        {
            case R8_Int:
            case R8G8_Int:
            case R8G8B8_Int:
            case R8G8B8A8_Int:
            case R16_Int:
            case R16G16_Int:
            case R16G16B16_Int:
            case R16G16B16A16_Int:
            case R32_Int:
            case R32G32_Int:
            case R32G32B32_Int:
            case R32G32B32A32_Int:                     return true;
            default:                                   break;
        }

        return false;
    }

    /* --- CONVERSIONS --- */

    f32 ImageFormatToChannelMemorySize(const ImageFormat format)
    {
        return ImageFormatToPixelMemorySize(format) / static_cast<f32>(ImageFormatToChannelCount(format));
    }

    f32 ImageFormatToPixelMemorySize(const ImageFormat format)
    {
        return static_cast<f32>(ImageFormatToBlockMemorySize(format)) / static_cast<f32>(ImageFormatToBlockSize(format));
    }

    u8 ImageFormatToChannelCount(const ImageFormat format)
    {
        using enum ImageFormat;

        switch (format)
        {
            case Undefined:                             break;

            case R8_Int:             
            case R8_UInt:             
            case R8_Norm:             
            case R8_UNorm:             
            case R8_SRGB:             
            case R16_Int:             
            case R16_UInt:             
            case R16_Norm:             
            case R16_UNorm:             
            case R16_Float:             
            case R32_Int:             
            case R32_UInt:             
            case R32_Float:             
            case R64_Int:             
            case R64_UInt:             
            case R64_Float:                             return 1;

            case R8G8_Int:             
            case R8G8_UInt:             
            case R8G8_Norm:             
            case R8G8_UNorm:             
            case R8G8_SRGB:             
            case R16G16_Int:             
            case R16G16_UInt:             
            case R16G16_Norm:             
            case R16G16_UNorm:             
            case R16G16_Float:             
            case R32G32_Int:             
            case R32G32_UInt:             
            case R32G32_Float:             
            case R64G64_Int:             
            case R64G64_UInt:             
            case R64G64_Float:                          return 2;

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
            case R64G64B64_Int:             
            case R64G64B64_UInt:             
            case R64G64B64_Float:                       return 3;

            case R8G8B8A8_Int:             
            case R8G8B8A8_UInt:             
            case R8G8B8A8_Norm:             
            case R8G8B8A8_UNorm:             
            case R8G8B8A8_SRGB:             
            case B8G8R8A8_UNorm:             
            case B8G8R8A8_SRGB:             
            case R16G16B16A16_Int:             
            case R16G16B16A16_UInt:             
            case R16G16B16A16_Norm:             
            case R16G16B16A16_UNorm:             
            case R16G16B16A16_Float:             
            case R32G32B32A32_Int:             
            case R32G32B32A32_UInt:             
            case R32G32B32A32_Float:             
            case R64G64B64A64_Int:             
            case R64G64B64A64_UInt:             
            case R64G64B64A64_Float:                    return 4;

            case D16_UNorm:             
            case D32_Float:                             return 1;

            case BC1_RGBA_UNorm:             
            case BC1_RGBA_SRGB:                         return 4;
            case BC1_RGB_UNorm:             
            case BC1_RGB_SRGB:                          return 3;
            case BC3_RGBA_UNorm:             
            case BC3_RGBA_SRGB:                         return 4;
            case BC4_R_UNorm:             
            case BC4_R_Norm:                            return 1;
            case BC5_RG_Norm:             
            case BC5_RG_UNorm:                          return 2;
            case BC6_HDR_RGB_Float:             
            case BC6_HDR_RGB_UFloat:                    return 3;
            case BC7_RGB_UNorm:             
            case BC7_RGB_SRGB:             
            case BC7_RGBA_UNorm:             
            case BC7_RGBA_SRGB:                         return 4;

            case ASTC_4x4_UNorm:             
            case ASTC_4x4_SRGB:             
            case ASTC_8x8_UNorm:             
            case ASTC_8x8_SRGB:                         return 1;
        }

        return 0;
    }

    u8 ImageFormatToBlockSize(const ImageFormat format)
    {
        using enum ImageFormat;

        switch (format)
        {
            case Undefined:                             break;

            case R8_Int:             
            case R8_UInt:             
            case R8_Norm:             
            case R8_UNorm:             
            case R8_SRGB:             
            case R8G8_Int:             
            case R8G8_UInt:             
            case R8G8_Norm:             
            case R8G8_UNorm:             
            case R8G8_SRGB:             
            case R8G8B8_Int:             
            case R8G8B8_UInt:             
            case R8G8B8_Norm:             
            case R8G8B8_UNorm:             
            case R8G8B8_SRGB:             
            case R8G8B8A8_Int:             
            case R8G8B8A8_UInt:             
            case R8G8B8A8_Norm:             
            case R8G8B8A8_UNorm:             
            case R8G8B8A8_SRGB:             
            case B8G8R8A8_UNorm:             
            case B8G8R8A8_SRGB:             

            case R16_Int:             
            case R16_UInt:             
            case R16_Norm:             
            case R16_UNorm:             
            case R16_Float:             
            case R16G16_Int:             
            case R16G16_UInt:             
            case R16G16_Norm:             
            case R16G16_UNorm:             
            case R16G16_Float:             
            case R16G16B16_Int:             
            case R16G16B16_UInt:             
            case R16G16B16_Norm:             
            case R16G16B16_UNorm:             
            case R16G16B16_Float:             
            case R16G16B16A16_Int:             
            case R16G16B16A16_UInt:             
            case R16G16B16A16_Norm:             
            case R16G16B16A16_UNorm:             
            case R16G16B16A16_Float:             

            case R32_Int:             
            case R32_UInt:             
            case R32_Float:             
            case R32G32_Int:             
            case R32G32_UInt:             
            case R32G32_Float:             
            case R32G32B32_Int:             
            case R32G32B32_UInt:             
            case R32G32B32_Float:             
            case R32G32B32A32_Int:             
            case R32G32B32A32_UInt:             
            case R32G32B32A32_Float:             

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
            case R64G64B64A64_Float:             

            case D16_UNorm:             
            case D32_Float:                             return 1;

            case BC1_RGB_UNorm:             
            case BC1_RGB_SRGB:             
            case BC1_RGBA_UNorm:             
            case BC1_RGBA_SRGB:             
            case BC3_RGBA_UNorm:             
            case BC3_RGBA_SRGB:             
            case BC4_R_Norm:             
            case BC4_R_UNorm:             
            case BC5_RG_Norm:             
            case BC5_RG_UNorm:             
            case BC6_HDR_RGB_Float:             
            case BC6_HDR_RGB_UFloat:             
            case BC7_RGB_UNorm:             
            case BC7_RGB_SRGB:             
            case BC7_RGBA_UNorm:             
            case BC7_RGBA_SRGB:                         return 4;

            case ASTC_4x4_UNorm:             
            case ASTC_4x4_SRGB:                         return 4;
            case ASTC_8x8_UNorm:             
            case ASTC_8x8_SRGB:                         return 8;
        }

        return 0;
    }

    u8 ImageFormatToBlockMemorySize(const ImageFormat format)
    {
        using enum ImageFormat;

        switch (format)
        {
            case Undefined:                             break;

            case R8_Int:             
            case R8_UInt:             
            case R8_Norm:             
            case R8_UNorm:             
            case R8_SRGB:                               return 1;

            case R8G8_Int:             
            case R8G8_UInt:             
            case R8G8_Norm:             
            case R8G8_UNorm:             
            case R8G8_SRGB:                             return 2;

            case R8G8B8_Int:             
            case R8G8B8_UInt:             
            case R8G8B8_Norm:             
            case R8G8B8_UNorm:             
            case R8G8B8_SRGB:                           return 3;

            case R8G8B8A8_Int:             
            case R8G8B8A8_UInt:             
            case R8G8B8A8_Norm:             
            case R8G8B8A8_UNorm:             
            case R8G8B8A8_SRGB:             
            case B8G8R8A8_UNorm:             
            case B8G8R8A8_SRGB:                         return 4;

            case R16_Int:             
            case R16_UInt:             
            case R16_Norm:             
            case R16_UNorm:             
            case R16_Float:                             return 2;
            case R16G16_Int:             
            case R16G16_UInt:             
            case R16G16_Norm:             
            case R16G16_UNorm:             
            case R16G16_Float:                          return 4;
            case R16G16B16_Int:             
            case R16G16B16_UInt:             
            case R16G16B16_Norm:             
            case R16G16B16_UNorm:             
            case R16G16B16_Float:                       return 6;
            case R16G16B16A16_Int:             
            case R16G16B16A16_UInt:             
            case R16G16B16A16_Norm:             
            case R16G16B16A16_UNorm:             
            case R16G16B16A16_Float:                    return 8;

            case R32_Int:             
            case R32_UInt:             
            case R32_Float:                             return 4;
            case R32G32_Int:             
            case R32G32_UInt:             
            case R32G32_Float:                          return 8;
            case R32G32B32_Int:             
            case R32G32B32_UInt:             
            case R32G32B32_Float:                       return 12;
            case R32G32B32A32_Int:             
            case R32G32B32A32_UInt:             
            case R32G32B32A32_Float:                    return 16;

            case R64_Int:             
            case R64_UInt:             
            case R64_Float:                             return 8;
            case R64G64_Int:             
            case R64G64_UInt:             
            case R64G64_Float:                          return 16;
            case R64G64B64_Int:             
            case R64G64B64_UInt:             
            case R64G64B64_Float:                       return 24;
            case R64G64B64A64_Int:             
            case R64G64B64A64_UInt:             
            case R64G64B64A64_Float:                    return 32;

            case D16_UNorm:                             return 2;
            case D32_Float:                             return 4;

            case BC1_RGB_UNorm:             
            case BC1_RGB_SRGB:             
            case BC1_RGBA_UNorm:             
            case BC1_RGBA_SRGB:             
            case BC4_R_Norm:             
            case BC4_R_UNorm:                       return 8;
            case BC3_RGBA_UNorm:             
            case BC3_RGBA_SRGB:             
            case BC5_RG_Norm:             
            case BC5_RG_UNorm:             
            case BC6_HDR_RGB_Float:             
            case BC6_HDR_RGB_UFloat:             
            case BC7_RGB_UNorm:             
            case BC7_RGB_SRGB:             
            case BC7_RGBA_UNorm:             
            case BC7_RGBA_SRGB:                     return 16;

            case ASTC_4x4_UNorm:             
            case ASTC_4x4_SRGB:             
            case ASTC_8x8_UNorm:             
            case ASTC_8x8_SRGB:                     return 16;
        }

        return 0;
    }

    /* --- CONSTRUCTORS --- */

    DeviceResult Device::CreateImage(const ImageCreateInfo& createInfo, std::unique_ptr<Image>&) const
    {
        const auto Invalid = [&createInfo](const std::string_view reason) -> DeviceResult
        {
            SR_ERROR("Cannot create image [{0}], as {1}", createInfo.name, reason);
            return DeviceResult::InvalidCreateInfo;
        };

        if (createInfo.dimensions.width == 0 || createInfo.dimensions.height == 0 || createInfo.dimensions.depth == 0) return Invalid("its dimensions must all be greater than [0]");
        if (createInfo.format == ImageFormat::Undefined) return Invalid("its format must not be [ImageFormat::Undefined]");
        if (createInfo.levelCount == 0 || createInfo.layerCount == 0) return Invalid("its level and layer counts must be greater than [0]");
        if (createInfo.usage == ImageUsage::Undefined) return Invalid("its usage must not be [ImageUsage::Undefined]");

        const u32 blockSize = ImageFormatToBlockSize(createInfo.format);
        if (createInfo.dimensions.width % blockSize != 0) return Invalid("its width must be divisible by the block size of its format");
        if (createInfo.dimensions.height > 1 && createInfo.dimensions.height % blockSize != 0) return Invalid("its height must either be [1], or be divisible by the block size of its format");
        if (createInfo.dimensions.depth > 1 && createInfo.dimensions.depth % blockSize != 0) return Invalid("its depth must either be [1], or be divisible by the block size of its format");

        if (createInfo.type == ImageType::Volume && createInfo.layerCount != 1) return Invalid("volume images must have exactly [1] layer");
        if (createInfo.type == ImageType::Cube && createInfo.dimensions.width != createInfo.dimensions.height) return Invalid("cube images must have equal width and height");
        if (createInfo.type == ImageType::Cube && createInfo.layerCount % 6 != 0) return Invalid("cube images must have a layer count divisible by [6]");
        if (createInfo.type != ImageType::Plane && createInfo.sampling != ImageSampling::x1) return Invalid("only plane images can be multisampled");

        if (createInfo.usage & ImageUsage::ColorAttachment && createInfo.usage & ImageUsage::DepthAttachment) return Invalid("its usage must not include both [ImageUsage::ColorAttachment] and [ImageUsage::DepthAttachment]");
        if (createInfo.usage & ImageUsage::Filter && !(createInfo.usage & ImageUsage::Sample)) return Invalid("its usage must include [ImageUsage::Sample] if it includes [ImageUsage::Filter]");
        if (createInfo.usage & ImageUsage::ResolverAttachment && createInfo.sampling == ImageSampling::x1) return Invalid("its usage must not include [ImageUsage::ResolverAttachment] unless it is multisampled");

        const DeviceLimits limits = GetLimits();
        u32 maxDimensions = 0;
        switch (createInfo.type)
        {
            case ImageType::Line:       { maxDimensions = limits.maxLineImageDimensions; break; }
            case ImageType::Plane:      { maxDimensions = limits.maxPlaneImageDimensions; break; }
            case ImageType::Volume:     { maxDimensions = limits.maxVolumeImageDimensions; break; }
            case ImageType::Cube:       { maxDimensions = limits.maxCubeImageDimensions; break; }
        }

        if (glm::max(createInfo.dimensions.width, glm::max(createInfo.dimensions.height, createInfo.dimensions.depth)) > maxDimensions)
        {
            SR_ERROR("Cannot create image [{0}], as its dimensions exceed the max of [{1}] for its type on device [{2}]", createInfo.name, maxDimensions, GetName());
            return DeviceResult::LimitExceeded;
        }

        if (!IsImageFormatSupported(createInfo.format, createInfo.usage))
        {
            SR_ERROR("Cannot create image [{0}], as device [{1}] does not support its format with its usage", createInfo.name, GetName());
            return DeviceResult::UnsupportedFormat;
        }

        if (!IsImageSamplingSupported(createInfo.sampling))
        {
            SR_ERROR("Cannot create image [{0}], as device [{1}] does not support its sampling", createInfo.name, GetName());
            return DeviceResult::UnsupportedFeature;
        }

        return DeviceResult::Success;
    }

    /* --- GETTER METHODS --- */

    u32 Image::GetWidth() const
    {
        return GetDimensions().width;
    }

    u32 Image::GetHeight() const
    {
        return GetDimensions().height;
    }

    u32 Image::GetDepth() const
    {
        return GetDimensions().depth;
    }

    u64 Image::GetMemorySize() const
    {
        const ImageFormat format = GetFormat();
        const u8 blockSize = ImageFormatToBlockSize(format);
        const u8 blockMemorySize = ImageFormatToBlockMemorySize(format);
        return glm::max(1U, (GetWidth() / blockSize)) * glm::max(1U, (GetHeight() / blockSize)) * glm::max(1U, (GetDepth() / blockSize)) * blockMemorySize;
    }

    /* --- PRIVATE METHODS --- */

    DeviceResourceID Image::GetShaderResourceID(const ImageType type, const bool storage) const
    {
        const std::optional<ImageID> resourceID = GetResourceID();
        if (!resourceID.has_value() || !(GetUsage() & (storage ? ImageUsage::Storage : ImageUsage::Sample)))
        {
            SR_WARNING("Cannot bind image [{0}] to shaders as a {1} image, as its usage does not feature [{2}]", GetName(), storage ? "storage" : "sampled", storage ? "ImageUsage::Storage" : "ImageUsage::Sample");
            return NULL_RESOURCE_ID;
        }

        if (GetType() != type)
        {
            SR_WARNING("Cannot bind image [{0}] to shaders as an image of type [{1}], as it is of type [{2}]", GetName(), ImageTypeToString(type), ImageTypeToString(GetType()));
            return NULL_RESOURCE_ID;
        }

        // Shaders have no image array or multisampled image types, and so cannot access such images correctly
        if (GetLayerCount() != (type == ImageType::Cube ? 6 : 1) || GetSampling() != ImageSampling::x1)
        {
            SR_WARNING("Cannot bind image [{0}] to shaders, as it is either layered, or multisampled", GetName());
            return NULL_RESOURCE_ID;
        }

        return std::to_underlying(*resourceID);
    }

}