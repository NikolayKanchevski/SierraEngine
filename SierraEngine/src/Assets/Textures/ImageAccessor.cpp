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
            /* === Reference: https://stackoverflow.com/a/60047308 === */

            f32 Float16ToFloat32(const u16 value)
            {
                const u32 bits = value;
                const u32 e = (bits & 0x7C00u) >> 10;
                const u32 m = (bits & 0x03FFu) << 13;
                const u32 v = std::bit_cast<u32>(static_cast<f32>(m)) >> 23;
                return std::bit_cast<f32>((bits & 0x8000u) << 16 | (e != 0) * ((e + 112) << 23 | m) | ((e == 0) & (m != 0)) * ((v - 37) << 23 | ((m << (150 - v)) & 0x007FE000)));
            }

            u16 Float32ToFloat16(const f32 value)
            {
                const u32 b = std::bit_cast<u32>(value) + 0x00001000;
                const u32 e = (b & 0x7F800000) >> 23;
                const u32 m = b & 0x007FFFFF;
                return static_cast<u16>((b & 0x80000000) >> 16 | (e > 112) * ((((e - 112) << 10) &  0x7C00) | m >> 13) | ((e < 113) & (e > 101)) * ((((0x007FF000 + m) >> (125 - e)) + 1) >> 1) | (e > 143) * 0x7FFF);
            }

            template<typename Channel>
            using ChannelView = std::mdspan<Channel, std::dextents<size, 3>>;

            template<NumericType Numeric>
            [[nodiscard]] ChannelView<const Numeric> GetChannels(const LoadedImage& image)
            {
                return ChannelView<const Numeric>(reinterpret_cast<const Numeric*>(image.buffer.data()), image.dimensions.height, image.dimensions.width, Sierra::ImageFormatToChannelCount(image.format));
            }

            template<NumericType Numeric>
            [[nodiscard]] ChannelView<Numeric> GetChannels(LoadedImage& image)
            {
                return ChannelView<Numeric>(reinterpret_cast<Numeric*>(image.buffer.data()), image.dimensions.height, image.dimensions.width, Sierra::ImageFormatToChannelCount(image.format));
            }

            template<NumericType Numeric>
            [[nodiscard]] f64x4 ReadChannels(const LoadedImage& image, const u32x2 coordinate)
            {
                const ChannelView<const Numeric> channels = GetChannels<Numeric>(image);

                f64x4 color = { 0.0, 0.0, 0.0, 0.0 };
                for (size i = 0; i < channels.extent(2); i++)
                {
                    constexpr f64 DIVISOR = FloatingPointType<Numeric> ? 1.0 : static_cast<f64>(std::numeric_limits<Numeric>::max());
                    color[i] = static_cast<f64>(channels[coordinate.y, coordinate.x, i]) / DIVISOR;
                }

                return color;
            }

            template<NumericType Numeric>
            void WriteChannels(LoadedImage& image, const u32x2 coordinate, const f64x4 color)
            {
                const ChannelView<Numeric> channels = GetChannels<Numeric>(image);
                for (size i = 0; i < channels.extent(2); i++)
                {
                    constexpr f64 MULTIPLIER = FloatingPointType<Numeric> ? 1.0 : static_cast<f64>(std::numeric_limits<Numeric>::max());
                    channels[coordinate.y, coordinate.x, i] = static_cast<Numeric>(color[i] * MULTIPLIER);
                }
            }
        }
    }

    std::optional<f64x4> ImageAccessor::ReadPixel(const LoadedImage& image, const u32x2 coordinate)
    {
        if (coordinate.x >= image.dimensions.width || coordinate.y >= image.dimensions.height)
        {
            APP_WARNING("Could not get pixel [{0}, {1}] of image, as it lies outside its dimensions of [{2}x{3}]", coordinate.x, coordinate.y, image.dimensions.width, image.dimensions.height);
            return std::nullopt;
        }

        switch (image.format)
        {
            case Sierra::ImageFormat::R8_Int:
            case Sierra::ImageFormat::R8G8_Int:
            case Sierra::ImageFormat::R8G8B8_Int:
            case Sierra::ImageFormat::R8G8B8A8_Int:
            {
                return ReadChannels<i8>(image, coordinate);
            }
            case Sierra::ImageFormat::R16_Int:
            case Sierra::ImageFormat::R16G16_Int:
            case Sierra::ImageFormat::R16G16B16_Int:
            case Sierra::ImageFormat::R16G16B16A16_Int:
            {
                return ReadChannels<i16>(image, coordinate);
            }
            case Sierra::ImageFormat::R32_Int:
            case Sierra::ImageFormat::R32G32_Int:
            case Sierra::ImageFormat::R32G32B32_Int:
            case Sierra::ImageFormat::R32G32B32A32_Int:
            {
                return ReadChannels<i32>(image, coordinate);
            }
            case Sierra::ImageFormat::R64_Int:
            case Sierra::ImageFormat::R64G64_Int:
            case Sierra::ImageFormat::R64G64B64_Int:
            case Sierra::ImageFormat::R64G64B64A64_Int:
            {
                return ReadChannels<i64>(image, coordinate);
            }

            case Sierra::ImageFormat::R8_UInt:
            case Sierra::ImageFormat::R8G8_UInt:
            case Sierra::ImageFormat::R8G8B8_UInt:
            case Sierra::ImageFormat::R8G8B8A8_UInt:
            {
                return ReadChannels<u8>(image, coordinate);
            }
            case Sierra::ImageFormat::R16_UInt:
            case Sierra::ImageFormat::R16G16_UInt:
            case Sierra::ImageFormat::R16G16B16_UInt:
            case Sierra::ImageFormat::R16G16B16A16_UInt:
            {
                return ReadChannels<u16>(image, coordinate);
            }
            case Sierra::ImageFormat::R32_UInt:
            case Sierra::ImageFormat::R32G32_UInt:
            case Sierra::ImageFormat::R32G32B32_UInt:
            case Sierra::ImageFormat::R32G32B32A32_UInt:
            {
                return ReadChannels<u32>(image, coordinate);
            }
            case Sierra::ImageFormat::R64_UInt:
            case Sierra::ImageFormat::R64G64_UInt:
            case Sierra::ImageFormat::R64G64B64_UInt:
            case Sierra::ImageFormat::R64G64B64A64_UInt:
            {
                return ReadChannels<u64>(image, coordinate);
            }
            case Sierra::ImageFormat::R8_Norm:
            case Sierra::ImageFormat::R8G8_Norm:
            case Sierra::ImageFormat::R8G8B8_Norm:
            case Sierra::ImageFormat::R8G8B8A8_Norm:
            {
                return ReadChannels<i8>(image, coordinate);
            }
            case Sierra::ImageFormat::R16_Norm:
            case Sierra::ImageFormat::R16G16_Norm:
            case Sierra::ImageFormat::R16G16B16_Norm:
            case Sierra::ImageFormat::R16G16B16A16_Norm:
            {
                return ReadChannels<i16>(image, coordinate);
            }
            case Sierra::ImageFormat::R8_UNorm:
            case Sierra::ImageFormat::R8G8_UNorm:
            case Sierra::ImageFormat::R8G8B8_UNorm:
            case Sierra::ImageFormat::R8G8B8A8_UNorm:
            case Sierra::ImageFormat::B8G8R8A8_UNorm:
            {
                return ReadChannels<u8>(image, coordinate);
            }
            case Sierra::ImageFormat::R16_UNorm:
            case Sierra::ImageFormat::R16G16_UNorm:
            case Sierra::ImageFormat::R16G16B16_UNorm:
            case Sierra::ImageFormat::R16G16B16A16_UNorm:
            {
                return ReadChannels<u16>(image, coordinate);
            }
            case Sierra::ImageFormat::R16_Float:
            case Sierra::ImageFormat::R16G16_Float:
            case Sierra::ImageFormat::R16G16B16_Float:
            case Sierra::ImageFormat::R16G16B16A16_Float:
            {
                // Manually handle float16, as such type does not exist (we represent it using an u16)
                const ChannelView<const u16> channels = GetChannels<u16>(image);

                f64x4 color = { 0.0, 0.0, 0.0, 0.0 };
                for (size i = 0; i < channels.extent(2); i++)
                {
                    color[i] = static_cast<f64>(Float16ToFloat32(channels[coordinate.y, coordinate.x, i]));
                }
                return color;
            }
            case Sierra::ImageFormat::R32_Float:
            case Sierra::ImageFormat::R32G32_Float:
            case Sierra::ImageFormat::R32G32B32_Float:
            case Sierra::ImageFormat::R32G32B32A32_Float:
            {
                return ReadChannels<f32>(image, coordinate);
            }
            case Sierra::ImageFormat::R64_Float:
            case Sierra::ImageFormat::R64G64_Float:
            case Sierra::ImageFormat::R64G64B64_Float:
            case Sierra::ImageFormat::R64G64B64A64_Float:
            {
                return ReadChannels<f64>(image, coordinate);
            }
            default:
            {
                break;
            }
        }

        APP_WARNING("Could not get pixel [{0}, {1}] of image, as it is not of a basic format", coordinate.x, coordinate.y);
        return std::nullopt;
    }

    bool ImageAccessor::WritePixel(LoadedImage& image, const u32x2 coordinate, const f64x4 color)
    {
        if (coordinate.x >= image.dimensions.width || coordinate.y >= image.dimensions.height)
        {
            APP_WARNING("Could not set pixel [{0}, {1}] of image, as it lies outside its dimensions of [{2}x{3}]", coordinate.x, coordinate.y, image.dimensions.width, image.dimensions.height);
            return false;
        }

        switch (image.format)
        {
            case Sierra::ImageFormat::R8_Int:
            case Sierra::ImageFormat::R8G8_Int:
            case Sierra::ImageFormat::R8G8B8_Int:
            case Sierra::ImageFormat::R8G8B8A8_Int:
            {
                WriteChannels<i8>(image, coordinate, color);
                return true;
            }
            case Sierra::ImageFormat::R16_Int:
            case Sierra::ImageFormat::R16G16_Int:
            case Sierra::ImageFormat::R16G16B16_Int:
            case Sierra::ImageFormat::R16G16B16A16_Int:
            {
                WriteChannels<i16>(image, coordinate, color);
                return true;
            }
            case Sierra::ImageFormat::R32_Int:
            case Sierra::ImageFormat::R32G32_Int:
            case Sierra::ImageFormat::R32G32B32_Int:
            case Sierra::ImageFormat::R32G32B32A32_Int:
            {
                WriteChannels<i32>(image, coordinate, color);
                return true;
            }
            case Sierra::ImageFormat::R64_Int:
            case Sierra::ImageFormat::R64G64_Int:
            case Sierra::ImageFormat::R64G64B64_Int:
            case Sierra::ImageFormat::R64G64B64A64_Int:
            {
                WriteChannels<i64>(image, coordinate, color);
                return true;
            }

            case Sierra::ImageFormat::R8_UInt:
            case Sierra::ImageFormat::R8G8_UInt:
            case Sierra::ImageFormat::R8G8B8_UInt:
            case Sierra::ImageFormat::R8G8B8A8_UInt:
            {
                WriteChannels<u8>(image, coordinate, color);
                return true;
            }
            case Sierra::ImageFormat::R16_UInt:
            case Sierra::ImageFormat::R16G16_UInt:
            case Sierra::ImageFormat::R16G16B16_UInt:
            case Sierra::ImageFormat::R16G16B16A16_UInt:
            {
                WriteChannels<u16>(image, coordinate, color);
                return true;
            }
            case Sierra::ImageFormat::R32_UInt:
            case Sierra::ImageFormat::R32G32_UInt:
            case Sierra::ImageFormat::R32G32B32_UInt:
            case Sierra::ImageFormat::R32G32B32A32_UInt:
            {
                WriteChannels<u32>(image, coordinate, color);
                return true;
            }
            case Sierra::ImageFormat::R64_UInt:
            case Sierra::ImageFormat::R64G64_UInt:
            case Sierra::ImageFormat::R64G64B64_UInt:
            case Sierra::ImageFormat::R64G64B64A64_UInt:
            {
                WriteChannels<u64>(image, coordinate, color);
                return true;
            }
            case Sierra::ImageFormat::R8_Norm:
            case Sierra::ImageFormat::R8G8_Norm:
            case Sierra::ImageFormat::R8G8B8_Norm:
            case Sierra::ImageFormat::R8G8B8A8_Norm:
            {
                WriteChannels<i8>(image, coordinate, color);
                return true;
            }
            case Sierra::ImageFormat::R16_Norm:
            case Sierra::ImageFormat::R16G16_Norm:
            case Sierra::ImageFormat::R16G16B16_Norm:
            case Sierra::ImageFormat::R16G16B16A16_Norm:
            {
                WriteChannels<i16>(image, coordinate, color);
                return true;
            }
            case Sierra::ImageFormat::R8_UNorm:
            case Sierra::ImageFormat::R8G8_UNorm:
            case Sierra::ImageFormat::R8G8B8_UNorm:
            case Sierra::ImageFormat::R8G8B8A8_UNorm:
            case Sierra::ImageFormat::B8G8R8A8_UNorm:
            {
                WriteChannels<u8>(image, coordinate, color);
                return true;
            }
            case Sierra::ImageFormat::R16_UNorm:
            case Sierra::ImageFormat::R16G16_UNorm:
            case Sierra::ImageFormat::R16G16B16_UNorm:
            case Sierra::ImageFormat::R16G16B16A16_UNorm:
            {
                WriteChannels<u16>(image, coordinate, color);
                return true;
            }
            case Sierra::ImageFormat::R16_Float:
            case Sierra::ImageFormat::R16G16_Float:
            case Sierra::ImageFormat::R16G16B16_Float:
            case Sierra::ImageFormat::R16G16B16A16_Float:
            {
                // Manually handle float16, as such type does not exist (we represent it using an u16)
                const ChannelView<u16> channels = GetChannels<u16>(image);
                for (size i = 0; i < channels.extent(2); i++)
                {
                    channels[coordinate.y, coordinate.x, i] = Float32ToFloat16(static_cast<f32>(color[i]));
                }
                return true;
            }
            case Sierra::ImageFormat::R32_Float:
            case Sierra::ImageFormat::R32G32_Float:
            case Sierra::ImageFormat::R32G32B32_Float:
            case Sierra::ImageFormat::R32G32B32A32_Float:
            {
                WriteChannels<f32>(image, coordinate, color);
                return true;
            }
            case Sierra::ImageFormat::R64_Float:
            case Sierra::ImageFormat::R64G64_Float:
            case Sierra::ImageFormat::R64G64B64_Float:
            case Sierra::ImageFormat::R64G64B64A64_Float:
            {
                WriteChannels<f64>(image, coordinate, color);
                return true;
            }
            default:
            {
                break;
            }
        }

        APP_WARNING("Could not set pixel [{0}, {1}] of image, as it is not of a basic format", coordinate.x, coordinate.y);
        return false;
    }
}
