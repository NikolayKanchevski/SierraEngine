//
// Created by Nikolay Kanchevski on 10.10.25.
//

#include "ImageAccessor.h"

namespace SierraEngine
{

    namespace ImageAccessor
    {
        namespace
        {
            // NOTE: These are necessary, as bit_cast doesn't work on Android

            u32 ConvertFloatBitsToUInt(const f32 x)
            {
                return *reinterpret_cast<const u32*>(&x);
            }

            f32 ConvertUIntBitsToFloat(const u32 value)
            {
                return *reinterpret_cast<const f32*>(&value);
            }

            /* === Reference: https://stackoverflow.com/a/60047308 === */

            f32 Float16ToFloat32(const u16 value)
            {
                const u32 bits = value;
                const u32 e = (bits & 0x7C00u) >> 10;
                const u32 m = (bits & 0x03FFu) << 13;
                const u32 v = ConvertFloatBitsToUInt(static_cast<f32>(m)) >> 23;
                return ConvertUIntBitsToFloat((bits & 0x8000u) << 16 | (e != 0) * ((e + 112) << 23 | m) | ((e == 0) & (m != 0)) * ((v - 37) << 23 | ((m << (150 - v)) & 0x007FE000)));
            }

            u16 Float32ToFloat16(const f32 value)
            {
                const u32 b = ConvertFloatBitsToUInt(value) + 0x00001000;
                const u32 e = (b & 0x7F800000) >> 23;
                const u32 m = b & 0x007FFFFF;
                return static_cast<u16>((b & 0x80000000) >> 16 | (e > 112) * ((((e - 112) << 10) &  0x7C00) | m >> 13) | ((e < 113) & (e > 101)) * ((((0x007FF000 + m) >> (125 - e)) + 1) >> 1) | (e > 143) * 0x7FFF);
            }

            template<NumericType Numeric>
            [[nodiscard]] f64x4 ReadPixel(const void* pixel, const u8 channelCount)
            {
                f64x4 color = { 0.0f, 0.0f, 0.0f, 0.0f };
                for (u8 i = 0; i < channelCount; i++)
                {
                    constexpr f64 DIVISOR = FloatingPointType<Numeric> ? 1.0 : static_cast<f64>(std::numeric_limits<Numeric>::max());
                    color[i] = static_cast<f64>(reinterpret_cast<const Numeric*>(pixel)[i]) / DIVISOR;
                }

                return color;
            }

            template<NumericType Numeric>
            void WritePixel(void* pixel, const u8 channelCount, const f64x4 color)
            {
                for (u8 i = 0; i < channelCount; i++)
                {
                    constexpr f64 MULTIPLIER = FloatingPointType<Numeric> ? 1.0 : static_cast<f64>(std::numeric_limits<Numeric>::max());
                    reinterpret_cast<Numeric*>(pixel)[i] = static_cast<Numeric>(static_cast<f64>(color[i]) * MULTIPLIER);
                }
            }
        }
    }

    f64x4 ImageAccessor::ReadPixel(const LoadedImage& image, const u32x2 coordinate)
    {
        APP_THROW_IF(coordinate.x >= image.dimensions.width, Sierra::ValueOutOfRangeError("Cannot get pixel at invalid position at the horizontal axis of image", coordinate.x, 0U, image.dimensions.width));
        APP_THROW_IF(coordinate.y >= image.dimensions.height, Sierra::ValueOutOfRangeError("Cannot get pixel at invalid position at the vertical axis of image", coordinate.y, 0U, image.dimensions.height));

        const u8 channelCount = Sierra::ImageFormatToChannelCount(image.format);
        const u8 channelMemorySize = static_cast<u8>(Sierra::ImageFormatToChannelMemorySize(image.format));

        const u8* pixel = image.buffer.data() + (coordinate.y * image.dimensions.width + coordinate.x) * channelCount * channelMemorySize;
        switch (image.format)
        {
            case Sierra::ImageFormat::R8_Int:
            case Sierra::ImageFormat::R8G8_Int:
            case Sierra::ImageFormat::R8G8B8_Int:
            case Sierra::ImageFormat::R8G8B8A8_Int:
            {
                return ReadPixel<i8>(pixel, channelCount);
            }
            case Sierra::ImageFormat::R16_Int:
            case Sierra::ImageFormat::R16G16_Int:
            case Sierra::ImageFormat::R16G16B16_Int:
            case Sierra::ImageFormat::R16G16B16A16_Int:
            {
                return ReadPixel<i16>(pixel, channelCount);
            }
            case Sierra::ImageFormat::R32_Int:
            case Sierra::ImageFormat::R32G32_Int:
            case Sierra::ImageFormat::R32G32B32_Int:
            case Sierra::ImageFormat::R32G32B32A32_Int:
            {
                return ReadPixel<i32>(pixel, channelCount);
            }
            case Sierra::ImageFormat::R64_Int:
            case Sierra::ImageFormat::R64G64_Int:
            case Sierra::ImageFormat::R64G64B64_Int:
            case Sierra::ImageFormat::R64G64B64A64_Int:
            {
                return ReadPixel<i64>(pixel, channelCount);
            }

            case Sierra::ImageFormat::R8_UInt:
            case Sierra::ImageFormat::R8G8_UInt:
            case Sierra::ImageFormat::R8G8B8_UInt:
            case Sierra::ImageFormat::R8G8B8A8_UInt:
            {
                return ReadPixel<u8>(pixel, channelCount);
            }
            case Sierra::ImageFormat::R16_UInt:
            case Sierra::ImageFormat::R16G16_UInt:
            case Sierra::ImageFormat::R16G16B16_UInt:
            case Sierra::ImageFormat::R16G16B16A16_UInt:
            {
                return ReadPixel<u16>(pixel, channelCount);
            }
            case Sierra::ImageFormat::R32_UInt:
            case Sierra::ImageFormat::R32G32_UInt:
            case Sierra::ImageFormat::R32G32B32_UInt:
            case Sierra::ImageFormat::R32G32B32A32_UInt:
            {
                return ReadPixel<u32>(pixel, channelCount);
            }
            case Sierra::ImageFormat::R64_UInt:
            case Sierra::ImageFormat::R64G64_UInt:
            case Sierra::ImageFormat::R64G64B64_UInt:
            case Sierra::ImageFormat::R64G64B64A64_UInt:
            {
                return ReadPixel<u64>(pixel, channelCount);
            }
            case Sierra::ImageFormat::R8_Norm:
            case Sierra::ImageFormat::R8G8_Norm:
            case Sierra::ImageFormat::R8G8B8_Norm:
            case Sierra::ImageFormat::R8G8B8A8_Norm:
            {
                return ReadPixel<i8>(pixel, channelCount);
            }
            case Sierra::ImageFormat::R16_Norm:
            case Sierra::ImageFormat::R16G16_Norm:
            case Sierra::ImageFormat::R16G16B16_Norm:
            case Sierra::ImageFormat::R16G16B16A16_Norm:
            {
                return ReadPixel<i16>(pixel, channelCount);
            }
            case Sierra::ImageFormat::R8_UNorm:
            case Sierra::ImageFormat::R8G8_UNorm:
            case Sierra::ImageFormat::R8G8B8_UNorm:
            case Sierra::ImageFormat::R8G8B8A8_UNorm:
            case Sierra::ImageFormat::B8G8R8A8_UNorm:
            {
                return ReadPixel<u8>(pixel, channelCount);
            }
            case Sierra::ImageFormat::R16_UNorm:
            case Sierra::ImageFormat::R16G16_UNorm:
            case Sierra::ImageFormat::R16G16B16_UNorm:
            case Sierra::ImageFormat::R16G16B16A16_UNorm:
            {
                return ReadPixel<u16>(pixel, channelCount);
            }
            case Sierra::ImageFormat::R16_Float:
            case Sierra::ImageFormat::R16G16_Float:
            case Sierra::ImageFormat::R16G16B16_Float:
            case Sierra::ImageFormat::R16G16B16A16_Float:
            {
                // Manually handle float16, as such type does not exist (we represent it using an u16)
                f64x4 color = { 0.0f, 0.0f, 0.0f, 0.0f };
                for (u8 i = 0; i < channelCount; i++)
                {
                    color[i] = static_cast<f64>(Float16ToFloat32(reinterpret_cast<const u16*>(pixel)[i]));
                }
                return color;
            }
            case Sierra::ImageFormat::R32_Float:
            case Sierra::ImageFormat::R32G32_Float:
            case Sierra::ImageFormat::R32G32B32_Float:
            case Sierra::ImageFormat::R32G32B32A32_Float:
            {
                return ReadPixel<f32>(pixel, channelCount);
            }
            case Sierra::ImageFormat::R64_Float:
            case Sierra::ImageFormat::R64G64_Float:
            case Sierra::ImageFormat::R64G64B64_Float:
            case Sierra::ImageFormat::R64G64B64A64_Float:
            {
                return ReadPixel<f64>(pixel, channelCount);
            }
            default:
            {
                break;
            }
        }

        APP_WARNING("Could not get pixel [{0}, {1}] of image, as it is not of a basic format", coordinate.x, coordinate.y);
        return { };
    }

    void ImageAccessor::WritePixel(LoadedImage& image, const u32x2 coordinate, const f64x4 color)
    {
        APP_THROW_IF(coordinate.x >= image.dimensions.width, Sierra::ValueOutOfRangeError("Cannot set pixel at invalid position at the horizontal axis of image", coordinate.x, 0U, image.dimensions.width));
        APP_THROW_IF(coordinate.y >= image.dimensions.height, Sierra::ValueOutOfRangeError("Cannot set pixel at invalid position at the vertical axis of image", coordinate.y, 0U, image.dimensions.height));

        const u8 channelCount = Sierra::ImageFormatToChannelCount(image.format);
        const u8 channelMemorySize = static_cast<u8>(Sierra::ImageFormatToChannelMemorySize(image.format));

        u8* pixel = image.buffer.data() + (coordinate.y * image.dimensions.width + coordinate.x) * channelCount * channelMemorySize;
        switch (image.format)
        {
            case Sierra::ImageFormat::R8_Int:
            case Sierra::ImageFormat::R8G8_Int:
            case Sierra::ImageFormat::R8G8B8_Int:
            case Sierra::ImageFormat::R8G8B8A8_Int:
            {
                WritePixel<i8>(pixel, channelCount, color);
                return;
            }
            case Sierra::ImageFormat::R16_Int:
            case Sierra::ImageFormat::R16G16_Int:
            case Sierra::ImageFormat::R16G16B16_Int:
            case Sierra::ImageFormat::R16G16B16A16_Int:
            {
                WritePixel<i16>(pixel, channelCount, color);
                return;
            }
            case Sierra::ImageFormat::R32_Int:
            case Sierra::ImageFormat::R32G32_Int:
            case Sierra::ImageFormat::R32G32B32_Int:
            case Sierra::ImageFormat::R32G32B32A32_Int:
            {
                WritePixel<i32>(pixel, channelCount, color);
                return;
            }
            case Sierra::ImageFormat::R64_Int:
            case Sierra::ImageFormat::R64G64_Int:
            case Sierra::ImageFormat::R64G64B64_Int:
            case Sierra::ImageFormat::R64G64B64A64_Int:
            {
                WritePixel<i64>(pixel, channelCount, color);
                return;
            }

            case Sierra::ImageFormat::R8_UInt:
            case Sierra::ImageFormat::R8G8_UInt:
            case Sierra::ImageFormat::R8G8B8_UInt:
            case Sierra::ImageFormat::R8G8B8A8_UInt:
            {
                WritePixel<u8>(pixel, channelCount, color);
                return;
            }
            case Sierra::ImageFormat::R16_UInt:
            case Sierra::ImageFormat::R16G16_UInt:
            case Sierra::ImageFormat::R16G16B16_UInt:
            case Sierra::ImageFormat::R16G16B16A16_UInt:
            {
                WritePixel<u16>(pixel, channelCount, color);
                return;
            }
            case Sierra::ImageFormat::R32_UInt:
            case Sierra::ImageFormat::R32G32_UInt:
            case Sierra::ImageFormat::R32G32B32_UInt:
            case Sierra::ImageFormat::R32G32B32A32_UInt:
            {
                WritePixel<u32>(pixel, channelCount, color);
                return;
            }
            case Sierra::ImageFormat::R64_UInt:
            case Sierra::ImageFormat::R64G64_UInt:
            case Sierra::ImageFormat::R64G64B64_UInt:
            case Sierra::ImageFormat::R64G64B64A64_UInt:
            {
                WritePixel<u64>(pixel, channelCount, color);
                return;
            }
            case Sierra::ImageFormat::R8_Norm:
            case Sierra::ImageFormat::R8G8_Norm:
            case Sierra::ImageFormat::R8G8B8_Norm:
            case Sierra::ImageFormat::R8G8B8A8_Norm:
            {
                WritePixel<i8>(pixel, channelCount, color);
                return;
            }
            case Sierra::ImageFormat::R16_Norm:
            case Sierra::ImageFormat::R16G16_Norm:
            case Sierra::ImageFormat::R16G16B16_Norm:
            case Sierra::ImageFormat::R16G16B16A16_Norm:
            {
                WritePixel<i16>(pixel, channelCount, color);
                return;
            }
            case Sierra::ImageFormat::R8_UNorm:
            case Sierra::ImageFormat::R8G8_UNorm:
            case Sierra::ImageFormat::R8G8B8_UNorm:
            case Sierra::ImageFormat::R8G8B8A8_UNorm:
            case Sierra::ImageFormat::B8G8R8A8_UNorm:
            {
                WritePixel<u8>(pixel, channelCount, color);
                return;
            }
            case Sierra::ImageFormat::R16_UNorm:
            case Sierra::ImageFormat::R16G16_UNorm:
            case Sierra::ImageFormat::R16G16B16_UNorm:
            case Sierra::ImageFormat::R16G16B16A16_UNorm:
            {
                WritePixel<u16>(pixel, channelCount, color);
                return;
            }
            case Sierra::ImageFormat::R16_Float:
            case Sierra::ImageFormat::R16G16_Float:
            case Sierra::ImageFormat::R16G16B16_Float:
            case Sierra::ImageFormat::R16G16B16A16_Float:
            {
                // Manually handle float16, as such type does not exist (we represent it using an u16)
                for (u8 i = 0; i < channelCount; i++)
                {
                    *(reinterpret_cast<u16*>(pixel) + i) = Float32ToFloat16(static_cast<f32>(color[i]));
                }
                return;
            }
            case Sierra::ImageFormat::R32_Float:
            case Sierra::ImageFormat::R32G32_Float:
            case Sierra::ImageFormat::R32G32B32_Float:
            case Sierra::ImageFormat::R32G32B32A32_Float:
            {
                WritePixel<f32>(pixel, channelCount, color);
                return;
            }
            case Sierra::ImageFormat::R64_Float:
            case Sierra::ImageFormat::R64G64_Float:
            case Sierra::ImageFormat::R64G64B64_Float:
            case Sierra::ImageFormat::R64G64B64A64_Float:
            {
                WritePixel<f64>(pixel, channelCount, color);
                return;
            }
            default:
            {
                break;
            }
        }

        APP_WARNING("Could not set pixel [{0}, {1}] of image, as it is not of a basic format", coordinate.x, coordinate.y);
    }
}
