//
// Created by Nikolay Kanchevski on 6.12.23.
//

#include "Image.h"

namespace Sierra
{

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
            default:                                    break;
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

    Image::Image(const ImageCreateInfo& createInfo)
    {
        SR_THROW_IF(createInfo.name.empty(), InvalidValueError("Cannot create image, as specified name must not be empty"));

        SR_THROW_IF(createInfo.dimensions.width <= 0, InvalidValueError(SR_FORMAT("Cannot create image [{0}], as specified width must be greater than [0]", createInfo.name)));
        SR_THROW_IF(createInfo.dimensions.height <= 0, InvalidValueError(SR_FORMAT("Cannot create image [{0}], as specified height must be greater than [0]", createInfo.name)));
        SR_THROW_IF(createInfo.dimensions.depth <= 0, InvalidValueError(SR_FORMAT("Cannot create image [{0}], as specified depth must be greater than [0]", createInfo.name)));

        SR_THROW_IF(createInfo.dimensions.width % ImageFormatToBlockSize(createInfo.format) != 0, InvalidValueError(SR_FORMAT("Cannot create image [{0}], as specified width [{1}] must be divisible by the format's block size [{2}]", createInfo.name, createInfo.dimensions.width, ImageFormatToBlockSize(createInfo.format))));
        SR_THROW_IF(createInfo.dimensions.height > 1 && createInfo.dimensions.height % ImageFormatToBlockSize(createInfo.format) != 0, InvalidValueError(SR_FORMAT("Cannot create image [{0}], as specified height [{1}] must either be divisible by the format's block size [{2}], or be set to [1]", createInfo.name, createInfo.dimensions.height, ImageFormatToBlockSize(createInfo.format))));
        SR_THROW_IF(createInfo.dimensions.depth > 1 && createInfo.dimensions.depth % ImageFormatToBlockSize(createInfo.format) != 0, InvalidValueError(SR_FORMAT("Cannot create image [{0}], as specified depth [{1}] must either be divisible by the format's block size [{2}], or be set to [1]", createInfo.name, createInfo.dimensions.depth, ImageFormatToBlockSize(createInfo.format))));

        SR_THROW_IF(createInfo.format == ImageFormat::Undefined, InvalidValueError(SR_FORMAT("Cannot create image [{0}], as specified format must not be [ImageFormat::Undefined]", createInfo.name)));
        SR_THROW_IF(createInfo.levelCount <= 0, InvalidValueError(SR_FORMAT("Cannot create image [{0}], as specified level count must be greater than [0]", createInfo.name)));
        SR_THROW_IF(createInfo.layerCount <= 0, InvalidValueError(SR_FORMAT("Cannot create image [{0}], as specified layer count must be greater than [0]", createInfo.name)));

        SR_THROW_IF(createInfo.type == ImageType::Volume && createInfo.layerCount != 1, InvalidConfigurationError(SR_FORMAT("Cannot create image [{0}], as specified layer count must be [1] if specified type is [ImageType::Volume]", createInfo.name)));
        SR_THROW_IF(createInfo.type == ImageType::Cube && createInfo.dimensions.width != createInfo.dimensions.height, InvalidConfigurationError(SR_FORMAT("Cannot create image [{0}], as specified width and height must be equal if specified type is [ImageType::Cube]", createInfo.name)));
        SR_THROW_IF(createInfo.type == ImageType::Cube && createInfo.layerCount % 6 != 0, InvalidConfigurationError(SR_FORMAT("Cannot create image [{0}], as specified layer count must be a number divisible by 6 if specified type is [ImageType::Cube]", createInfo.name)));

        SR_THROW_IF(createInfo.usage == ImageUsage::Undefined, InvalidValueError(SR_FORMAT("Cannot create image [{0}], as specified usage must not be [ImageUsage::Undefined]", createInfo.name)));
        SR_THROW_IF(createInfo.usage & ImageUsage::ColorAttachment && createInfo.usage & ImageUsage::DepthAttachment, InvalidConfigurationError(SR_FORMAT("Cannot create image [{0}], as specified usage cannot include both [ImageUsage::ColorAttachment] & [ImageUsage::DepthAttachment]", createInfo.name)));
        SR_THROW_IF(createInfo.usage & ImageUsage::Filter && !(createInfo.usage & ImageUsage::Sample), InvalidConfigurationError(SR_FORMAT("Cannot create image [{0}], as specified usage cannot include [ImageUsage::Filtered] unless [ImageUsage::Sample] is present as well", createInfo.name)));
        SR_THROW_IF(createInfo.usage & ImageUsage::ResolverAttachment && createInfo.sampling == ImageSampling::x1, InvalidConfigurationError(SR_FORMAT("Cannot create image [{0}], as specified usage cannot include [ImageUsage::ResolverAttachment] unless specified sampling differs from [ImageSampling::x1]", createInfo.name)));
        SR_THROW_IF(createInfo.type != ImageType::Plane && createInfo.sampling != ImageSampling::x1, InvalidConfigurationError(SR_FORMAT("Cannot create image [{0}], as specified Sampling must be [ImageSampling::x1] if its type is not [ImageType::Plane]", createInfo.name)));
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

}