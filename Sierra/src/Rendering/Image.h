 //
// Created by Nikolay Kanchevski on 6.12.23.
//

#pragma once

#include "ImageType.h"
#include "DeviceResourceID.h"
#include "RenderingResource.h"
#include "../Utilities/Dimensions.h"
#include "../../include/Sierra/Sierra.slang"

namespace Sierra
{

    enum class ImageFormat : u16
    {
        Undefined,

        R8_Int,
        R8_UInt,
        R8_Norm,
        R8_UNorm,
        R8_SRGB,
        R8G8_Int,
        R8G8_UInt,
        R8G8_Norm,
        R8G8_UNorm,
        R8G8_SRGB,
        R8G8B8_Int,
        R8G8B8_UInt,
        R8G8B8_Norm,
        R8G8B8_UNorm,
        R8G8B8_SRGB,
        R8G8B8A8_Int,
        R8G8B8A8_UInt,
        R8G8B8A8_Norm,
        R8G8B8A8_UNorm,
        R8G8B8A8_SRGB,

        B8G8R8A8_UNorm,
        B8G8R8A8_SRGB,

        R16_Int,
        R16_UInt,
        R16_Norm,
        R16_UNorm,
        R16_Float,
        R16G16_Int,
        R16G16_UInt,
        R16G16_Norm,
        R16G16_UNorm,
        R16G16_Float,
        R16G16B16_Int,
        R16G16B16_UInt,
        R16G16B16_Norm,
        R16G16B16_UNorm,
        R16G16B16_Float,
        R16G16B16A16_Int,
        R16G16B16A16_UInt,
        R16G16B16A16_Norm,
        R16G16B16A16_UNorm,
        R16G16B16A16_Float,

        R32_Int,
        R32_UInt,
        R32_Float,
        R32G32_Int,
        R32G32_UInt,
        R32G32_Float,
        R32G32B32_Int,
        R32G32B32_UInt,
        R32G32B32_Float,
        R32G32B32A32_Int,
        R32G32B32A32_UInt,
        R32G32B32A32_Float,

        R64_Int,
        R64_UInt,
        R64_Float,
        R64G64_Int,
        R64G64_UInt,
        R64G64_Float,
        R64G64B64_Int,
        R64G64B64_UInt,
        R64G64B64_Float,
        R64G64B64A64_Int,
        R64G64B64A64_UInt,
        R64G64B64A64_Float,

        D16_UNorm,
        D32_Float,

        BC1_RGB_UNorm,
        BC1_RGB_SRGB,
        BC1_RGBA_UNorm,
        BC1_RGBA_SRGB,
        BC3_RGBA_UNorm,
        BC3_RGBA_SRGB,
        BC4_R_Norm,
        BC4_R_UNorm,
        BC5_RG_Norm,
        BC5_RG_UNorm,
        BC6_HDR_RGB_Float,
        BC6_HDR_RGB_UFloat,
        BC7_RGB_UNorm,
        BC7_RGB_SRGB,
        BC7_RGBA_UNorm,
        BC7_RGBA_SRGB,

        ASTC_4x4_UNorm,
        ASTC_4x4_SRGB,
        ASTC_8x8_UNorm,
        ASTC_8x8_SRGB
    };

    [[nodiscard]] SIERRA_API bool IsImageFormatDepth(ImageFormat format);
    [[nodiscard]] SIERRA_API bool IsImageFormatFloatingPoint(ImageFormat format);
    [[nodiscard]] SIERRA_API bool IsImageFormatUnsignedInteger(ImageFormat format);
    [[nodiscard]] SIERRA_API bool IsImageFormatSignedInteger(ImageFormat format);

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API f32 ImageFormatToPixelMemorySize(ImageFormat format);
    [[nodiscard]] SIERRA_API u8 ImageFormatToChannelCount(ImageFormat format);
    [[nodiscard]] SIERRA_API f32 ImageFormatToChannelMemorySize(ImageFormat format);

    [[nodiscard]] SIERRA_API u8 ImageFormatToBlockSize(ImageFormat format);
    [[nodiscard]] SIERRA_API u8 ImageFormatToBlockMemorySize(ImageFormat format);

    enum class ImageMemoryLocation : bool
    {
        Host,
        Device
    };

    enum class ImageUsage : u16
    {
        Undefined               = 0x0000,
        SourceMemory            = 0x0001,
        DestinationMemory       = 0x0002,
        Storage                 = 0x0004,
        Sample                  = 0x0008,
        Filter                  = 0x0010,
        ColorAttachment         = 0x0020,
        DepthAttachment         = 0x0040,
        InputAttachment         = 0x0080,
        ResolverAttachment      = 0x0100,
        TransientAttachment     = 0x0200
    };
    SR_DEFINE_ENUM_FLAG_OPERATORS(ImageUsage);

    enum class ImageSampling : u8
    {
        x1,
        x2,
        x4,
        x8,
        x16,
        x32,
        x64
    };

    enum class ImageChannelSwizzling : u8
    {
        Identity,
        Zero,
        One,
        Red,
        Green,
        Blue,
        Alpha
    };

    struct ImageSwizzling
    {
        ImageChannelSwizzling r = ImageChannelSwizzling::Identity;
        ImageChannelSwizzling g = ImageChannelSwizzling::Identity;
        ImageChannelSwizzling b = ImageChannelSwizzling::Identity;
        ImageChannelSwizzling a = ImageChannelSwizzling::Identity;

        /* --- OPERATORS --- */
        [[nodiscard]] bool operator==(const ImageSwizzling&) const = default;
    };

    struct ImageCreateInfo
    {
        std::string_view name = "Image";
        Dimensions3D dimensions = { };

        ImageType type = ImageType::Plane;
        ImageFormat format = ImageFormat::Undefined;

        u32 levelCount = 1;
        u32 layerCount = 1;
        ImageUsage usage = ImageUsage::Undefined;
        ImageSwizzling swizzling = { };

        ImageSampling sampling = ImageSampling::x1;
        ImageMemoryLocation memoryLocation = ImageMemoryLocation::Device;
    };

    class SIERRA_API Image : public virtual RenderingResource
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual Dimensions3D GetDimensions() const = 0;

        [[nodiscard]] u32 GetWidth() const;
        [[nodiscard]] u32 GetHeight() const;
        [[nodiscard]] u32 GetDepth() const;

        [[nodiscard]] virtual ImageFormat GetFormat() const = 0;
        [[nodiscard]] u64 GetMemorySize() const;

        [[nodiscard]] virtual u32 GetLevelCount() const = 0;
        [[nodiscard]] virtual u32 GetLayerCount() const = 0;

        [[nodiscard]] virtual ImageType GetType() const = 0;
        [[nodiscard]] virtual ImageUsage GetUsage() const = 0;
        [[nodiscard]] virtual ImageSampling GetSampling() const = 0;

        /* --- OPERATORS --- */
        template<ImageType TYPE, bool STORAGE>
        [[nodiscard]] operator ShaderImageHandle<TYPE, STORAGE>() const { return ShaderImageHandle<TYPE, STORAGE>(GetShaderResourceID(TYPE, STORAGE)); }

    protected:
        /* --- CONSTRUCTORS --- */
        Image() = default;

        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual std::optional<ImageID> GetResourceID() const = 0;

    private:
        /* --- GETTER METHODS --- */
        [[nodiscard]] DeviceResourceID GetShaderResourceID(ImageType type, bool storage) const;

    };

}
