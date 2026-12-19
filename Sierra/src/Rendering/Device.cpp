//
// Created by Nikolay Kanchevski on 21.11.23.
//

#include "Device.h"

namespace Sierra
{

    namespace
    {
        constexpr std::array R8_INT_CANDIDATES
        {
            ImageFormat::R8_Int,
            ImageFormat::R16_Int,
            ImageFormat::R8G8_Int,
            ImageFormat::R8G8B8_Int,
            ImageFormat::R32_Int,
            ImageFormat::R16G16_Int,
            ImageFormat::R8G8B8A8_Int,
            ImageFormat::R16G16B16_Int,
            ImageFormat::R64_Int,
            ImageFormat::R32G32_Int,
            ImageFormat::R16G16B16A16_Int,
            ImageFormat::R32G32B32_Int,
            ImageFormat::R64G64_Int,
            ImageFormat::R32G32B32A32_Int,
            ImageFormat::R64G64B64_Int,
            ImageFormat::R64G64B64A64_Int
        };

        constexpr std::array R8_UINT_CANDIDATES
        {
            ImageFormat::R8_UInt,
            ImageFormat::R16_UInt,
            ImageFormat::R8G8_UInt,
            ImageFormat::R8G8B8_UInt,
            ImageFormat::R32_UInt,
            ImageFormat::R16G16_UInt,
            ImageFormat::R8G8B8A8_UInt,
            ImageFormat::R16G16B16_UInt,
            ImageFormat::R64_UInt,
            ImageFormat::R32G32_UInt,
            ImageFormat::R16G16B16A16_UInt,
            ImageFormat::R32G32B32_UInt,
            ImageFormat::R64G64_UInt,
            ImageFormat::R32G32B32A32_UInt,
            ImageFormat::R64G64B64_UInt,
            ImageFormat::R64G64B64A64_UInt
        };

        constexpr std::array R8_NORM_CANDIDATES
        {
            ImageFormat::R8_Norm,
            ImageFormat::R16_Norm,
            ImageFormat::R8G8_Norm,
            ImageFormat::R8G8B8_Norm,
            ImageFormat::R16G16_Norm,
            ImageFormat::R8G8B8A8_Norm,
            ImageFormat::R16G16B16_Norm,
            ImageFormat::R16G16B16A16_Norm
        };

        constexpr std::array R8_UNORM_CANDIDATES
        {
            ImageFormat::R8_UNorm,
            ImageFormat::R16_UNorm,
            ImageFormat::R8G8_UNorm,
            ImageFormat::R8G8B8_UNorm,
            ImageFormat::R16G16_UNorm,
            ImageFormat::R8G8B8A8_UNorm,
            ImageFormat::R16G16B16_UNorm,
            ImageFormat::R16G16B16A16_UNorm
        };

        constexpr std::array R8_SRGB_CANDIDATES
        {
            ImageFormat::R8_SRGB,
            ImageFormat::R8G8_SRGB,
            ImageFormat::R8G8B8_SRGB,
            ImageFormat::R8G8B8A8_SRGB
        };

        constexpr std::array R8G8_INT_CANDIDATES
        {
            ImageFormat::R8G8_Int,
            ImageFormat::R8G8B8_Int,
            ImageFormat::R16G16_Int,
            ImageFormat::R8G8B8A8_Int,
            ImageFormat::R16G16B16_Int,
            ImageFormat::R32G32_Int,
            ImageFormat::R16G16B16A16_Int,
            ImageFormat::R32G32B32_Int,
            ImageFormat::R64G64_Int,
            ImageFormat::R32G32B32A32_Int,
            ImageFormat::R64G64B64_Int,
            ImageFormat::R64G64B64A64_Int
        };

        constexpr std::array R8G8_UINT_CANDIDATES
        {
            ImageFormat::R8G8_UInt,
            ImageFormat::R8G8B8_UInt,
            ImageFormat::R16G16_UInt,
            ImageFormat::R8G8B8A8_UInt,
            ImageFormat::R16G16B16_UInt,
            ImageFormat::R32G32_UInt,
            ImageFormat::R16G16B16A16_UInt,
            ImageFormat::R32G32B32_UInt,
            ImageFormat::R64G64_UInt,
            ImageFormat::R32G32B32A32_UInt,
            ImageFormat::R64G64B64_UInt,
            ImageFormat::R64G64B64A64_UInt
        };

        constexpr std::array R8G8_NORM_CANDIDATES
        {
            ImageFormat::R8G8_Norm,
            ImageFormat::R8G8B8_Norm,
            ImageFormat::R16G16_Norm,
            ImageFormat::R8G8B8A8_Norm,
            ImageFormat::R16G16B16_Norm,
            ImageFormat::R16G16B16A16_Norm
        };

        constexpr std::array R8G8_UNORM_CANDIDATES
        {
            ImageFormat::R8G8_UNorm,
            ImageFormat::R8G8B8_UNorm,
            ImageFormat::R16G16_UNorm,
            ImageFormat::R8G8B8A8_UNorm,
            ImageFormat::R16G16B16_UNorm,
            ImageFormat::R16G16B16A16_UNorm
        };

        constexpr std::array R8G8_SRGB_CANDIDATES
        {
            ImageFormat::R8G8_SRGB,
            ImageFormat::R8G8B8_SRGB,
            ImageFormat::R8G8B8A8_SRGB
        };

        constexpr std::array R8G8B8_INT_CANDIDATES
        {
            ImageFormat::R8G8B8_Int,
            ImageFormat::R8G8B8A8_Int,
            ImageFormat::R16G16B16_Int,
            ImageFormat::R16G16B16A16_Int,
            ImageFormat::R32G32B32_Int,
            ImageFormat::R32G32B32A32_Int,
            ImageFormat::R64G64B64_Int,
            ImageFormat::R64G64B64A64_Int
        };

        constexpr std::array R8G8B8_UINT_CANDIDATES
        {
            ImageFormat::R8G8B8_UInt,
            ImageFormat::R8G8B8A8_UInt,
            ImageFormat::R16G16B16_UInt,
            ImageFormat::R16G16B16A16_UInt,
            ImageFormat::R32G32B32_UInt,
            ImageFormat::R32G32B32A32_UInt,
            ImageFormat::R64G64B64_UInt,
            ImageFormat::R64G64B64A64_UInt
        };

        constexpr std::array R8G8B8_NORM_CANDIDATES
        {
            ImageFormat::R8G8B8_Norm,
            ImageFormat::R8G8B8A8_Norm,
            ImageFormat::R16G16B16_Norm,
            ImageFormat::R16G16B16A16_Norm
        };

        constexpr std::array R8G8B8_UNORM_CANDIDATES
        {
            ImageFormat::R8G8B8_UNorm,
            ImageFormat::R8G8B8A8_UNorm,
            ImageFormat::R16G16B16_UNorm,
            ImageFormat::R16G16B16A16_UNorm
        };

        constexpr std::array R8G8B8_SRGB_CANDIDATES
        {
            ImageFormat::R8G8B8_SRGB,
            ImageFormat::R8G8B8A8_SRGB
        };

        constexpr std::array R8G8B8A8_INT_CANDIDATES
        {
            ImageFormat::R8G8B8A8_Int,
            ImageFormat::R16G16B16A16_Int,
            ImageFormat::R32G32B32A32_Int,
            ImageFormat::R64G64B64A64_Int
        };

        constexpr std::array R8G8B8A8_UINT_CANDIDATES
        {
            ImageFormat::R8G8B8A8_UInt,
            ImageFormat::R16G16B16A16_UInt,
            ImageFormat::R32G32B32A32_UInt,
            ImageFormat::R64G64B64A64_UInt
        };

        constexpr std::array R8G8B8A8_NORM_CANDIDATES
        {
            ImageFormat::R8G8B8A8_Norm,
            ImageFormat::R16G16B16A16_Norm
        };

        constexpr std::array R8G8B8A8_UNORM_CANDIDATES
        {
            ImageFormat::R8G8B8A8_UNorm,
            ImageFormat::R16G16B16A16_UNorm
        };

        constexpr std::array R8G8B8A8_SRGB_CANDIDATES
        {
            ImageFormat::R8G8B8A8_SRGB
        };

        constexpr std::array R16_INT_CANDIDATES
        {
            ImageFormat::R16_Int,
            ImageFormat::R32_Int,
            ImageFormat::R16G16_Int,
            ImageFormat::R16G16B16_Int,
            ImageFormat::R64_Int,
            ImageFormat::R32G32_Int,
            ImageFormat::R16G16B16A16_Int,
            ImageFormat::R32G32B32_Int,
            ImageFormat::R64G64_Int,
            ImageFormat::R32G32B32A32_Int,
            ImageFormat::R64G64B64_Int,
            ImageFormat::R64G64B64A64_Int
        };

        constexpr std::array R16_UINT_CANDIDATES
        {
            ImageFormat::R16_UInt,
            ImageFormat::R32_UInt,
            ImageFormat::R16G16_UInt,
            ImageFormat::R16G16B16_UInt,
            ImageFormat::R64_UInt,
            ImageFormat::R32G32_UInt,
            ImageFormat::R16G16B16A16_UInt,
            ImageFormat::R32G32B32_UInt,
            ImageFormat::R64G64_UInt,
            ImageFormat::R32G32B32A32_UInt,
            ImageFormat::R64G64B64_UInt,
            ImageFormat::R64G64B64A64_UInt
        };

        constexpr std::array R16_NORM_CANDIDATES
        {
            ImageFormat::R16_Norm,
            ImageFormat::R16G16_Norm,
            ImageFormat::R16G16B16_Norm,
            ImageFormat::R16G16B16A16_Norm
        };

        constexpr std::array R16_UNORM_CANDIDATES
        {
            ImageFormat::R16_UNorm,
            ImageFormat::R16G16_UNorm,
            ImageFormat::R16G16B16_UNorm,
            ImageFormat::R16G16B16A16_UNorm
        };

        constexpr std::array R16_FLOAT_CANDIDATES
        {
            ImageFormat::R16_Float,
            ImageFormat::R32_Float,
            ImageFormat::R16G16_Float,
            ImageFormat::R16G16B16_Float,
            ImageFormat::R64_Float,
            ImageFormat::R32G32_Float,
            ImageFormat::R16G16B16A16_Float,
            ImageFormat::R32G32B32_Float,
            ImageFormat::R64G64_Float,
            ImageFormat::R32G32B32A32_Float,
            ImageFormat::R64G64B64_Float,
            ImageFormat::R64G64B64A64_Float
        };

        constexpr std::array R16G16_INT_CANDIDATES
        {
            ImageFormat::R16G16_Int,
            ImageFormat::R16G16B16_Int,
            ImageFormat::R32G32_Int,
            ImageFormat::R16G16B16A16_Int,
            ImageFormat::R32G32B32_Int,
            ImageFormat::R64G64_Int,
            ImageFormat::R32G32B32A32_Int,
            ImageFormat::R64G64B64_Int,
            ImageFormat::R64G64B64A64_Int
        };

        constexpr std::array R16G16_UINT_CANDIDATES
        {
            ImageFormat::R16G16_UInt,
            ImageFormat::R16G16B16_UInt,
            ImageFormat::R32G32_UInt,
            ImageFormat::R16G16B16A16_UInt,
            ImageFormat::R32G32B32_UInt,
            ImageFormat::R64G64_UInt,
            ImageFormat::R32G32B32A32_UInt,
            ImageFormat::R64G64B64_UInt,
            ImageFormat::R64G64B64A64_UInt
        };

        constexpr std::array R16G16_NORM_CANDIDATES
        {
            ImageFormat::R16G16_Norm,
            ImageFormat::R16G16B16_Norm,
            ImageFormat::R16G16B16A16_Norm
        };

        constexpr std::array R16G16_UNORM_CANDIDATES
        {
            ImageFormat::R16G16_UNorm,
            ImageFormat::R16G16B16_UNorm,
            ImageFormat::R16G16B16A16_UNorm
        };

        constexpr std::array R16G16_FLOAT_CANDIDATES
        {
            ImageFormat::R16G16_Float,
            ImageFormat::R16G16B16_Float,
            ImageFormat::R32G32_Float,
            ImageFormat::R16G16B16A16_Float,
            ImageFormat::R32G32B32_Float,
            ImageFormat::R64G64_Float,
            ImageFormat::R32G32B32A32_Float,
            ImageFormat::R64G64B64_Float,
            ImageFormat::R64G64B64A64_Float
        };

        constexpr std::array R16G16B16_INT_CANDIDATES
        {
            ImageFormat::R16G16B16_Int,
            ImageFormat::R16G16B16A16_Int,
            ImageFormat::R32G32B32_Int,
            ImageFormat::R32G32B32A32_Int,
            ImageFormat::R64G64B64_Int,
            ImageFormat::R64G64B64A64_Int
        };

        constexpr std::array R16G16B16_UINT_CANDIDATES
        {
            ImageFormat::R16G16B16_UInt,
            ImageFormat::R16G16B16A16_UInt,
            ImageFormat::R32G32B32_UInt,
            ImageFormat::R32G32B32A32_UInt,
            ImageFormat::R64G64B64_UInt,
            ImageFormat::R64G64B64A64_UInt
        };

        constexpr std::array R16G16B16_NORM_CANDIDATES
        {
            ImageFormat::R16G16B16_Norm,
            ImageFormat::R16G16B16A16_Norm
        };

        constexpr std::array R16G16B16_UNORM_CANDIDATES
        {
            ImageFormat::R16G16B16_UNorm,
            ImageFormat::R16G16B16A16_UNorm
        };

        constexpr std::array R16G16B16_FLOAT_CANDIDATES
        {
            ImageFormat::R16G16B16_Float,
            ImageFormat::R16G16B16A16_Float,
            ImageFormat::R32G32B32_Float,
            ImageFormat::R32G32B32A32_Float,
            ImageFormat::R64G64B64_Float,
            ImageFormat::R64G64B64A64_Float
        };

        constexpr std::array R16G16B16A16_INT_CANDIDATES
        {
            ImageFormat::R16G16B16A16_Int,
            ImageFormat::R32G32B32A32_Int,
            ImageFormat::R64G64B64A64_Int
        };

        constexpr std::array R16G16B16A16_UINT_CANDIDATES
        {
            ImageFormat::R16G16B16A16_UInt,
            ImageFormat::R32G32B32A32_UInt,
            ImageFormat::R64G64B64A64_UInt
        };

        constexpr std::array R16G16B16A16_NORM_CANDIDATES
        {
            ImageFormat::R16G16B16A16_Norm
        };

        constexpr std::array R16G16B16A16_UNORM_CANDIDATES
        {
            ImageFormat::R16G16B16A16_UNorm
        };

        constexpr std::array R16G16B16A16_FLOAT_CANDIDATES
        {
            ImageFormat::R16G16B16A16_Float,
            ImageFormat::R32G32B32A32_Float,
            ImageFormat::R64G64B64A64_Float
        };

        constexpr std::array R32_INT_CANDIDATES
        {
            ImageFormat::R32_Int,
            ImageFormat::R64_Int,
            ImageFormat::R32G32_Int,
            ImageFormat::R32G32B32_Int,
            ImageFormat::R64G64_Int,
            ImageFormat::R32G32B32A32_Int,
            ImageFormat::R64G64B64_Int,
            ImageFormat::R64G64B64A64_Int
        };

        constexpr std::array R32_UINT_CANDIDATES
        {
            ImageFormat::R32_UInt,
            ImageFormat::R64_UInt,
            ImageFormat::R32G32_UInt,
            ImageFormat::R32G32B32_UInt,
            ImageFormat::R64G64_UInt,
            ImageFormat::R32G32B32A32_UInt,
            ImageFormat::R64G64B64_UInt,
            ImageFormat::R64G64B64A64_UInt
        };

        constexpr std::array R32_FLOAT_CANDIDATES
        {
            ImageFormat::R32_Float,
            ImageFormat::R64_Float,
            ImageFormat::R32G32_Float,
            ImageFormat::R32G32B32_Float,
            ImageFormat::R64G64_Float,
            ImageFormat::R32G32B32A32_Float,
            ImageFormat::R64G64B64_Float,
            ImageFormat::R64G64B64A64_Float
        };

        constexpr std::array R32G32_INT_CANDIDATES
        {
            ImageFormat::R32G32_Int,
            ImageFormat::R32G32B32_Int,
            ImageFormat::R64G64_Int,
            ImageFormat::R32G32B32A32_Int,
            ImageFormat::R64G64B64_Int,
            ImageFormat::R64G64B64A64_Int
        };

        constexpr std::array R32G32_UINT_CANDIDATES
        {
            ImageFormat::R32G32_UInt,
            ImageFormat::R32G32B32_UInt,
            ImageFormat::R64G64_UInt,
            ImageFormat::R32G32B32A32_UInt,
            ImageFormat::R64G64B64_UInt,
            ImageFormat::R64G64B64A64_UInt
        };

        constexpr std::array R32G32_FLOAT_CANDIDATES
        {
            ImageFormat::R32G32_Float,
            ImageFormat::R32G32B32_Float,
            ImageFormat::R64G64_Float,
            ImageFormat::R32G32B32A32_Float,
            ImageFormat::R64G64B64_Float,
            ImageFormat::R64G64B64A64_Float
        };

        constexpr std::array R32G32B32_INT_CANDIDATES
        {
            ImageFormat::R32G32B32_Int,
            ImageFormat::R32G32B32A32_Int,
            ImageFormat::R64G64B64_Int,
            ImageFormat::R64G64B64A64_Int
        };

        constexpr std::array R32G32B32_UINT_CANDIDATES
        {
            ImageFormat::R32G32B32_UInt,
            ImageFormat::R32G32B32A32_UInt,
            ImageFormat::R64G64B64_UInt,
            ImageFormat::R64G64B64A64_UInt
        };

        constexpr std::array R32G32B32_FLOAT_CANDIDATES
        {
            ImageFormat::R32G32B32_Float,
            ImageFormat::R32G32B32A32_Float,
            ImageFormat::R64G64B64_Float,
            ImageFormat::R64G64B64A64_Float
        };

        constexpr std::array R32G32B32A32_INT_CANDIDATES
        {
            ImageFormat::R32G32B32A32_Int,
            ImageFormat::R64G64B64A64_Int
        };

        constexpr std::array R32G32B32A32_UINT_CANDIDATES
        {
            ImageFormat::R32G32B32A32_UInt,
            ImageFormat::R64G64B64A64_UInt
        };

        constexpr std::array R32G32B32A32_FLOAT_CANDIDATES
        {
            ImageFormat::R32G32B32A32_Float,
            ImageFormat::R64G64B64A64_Float
        };

        constexpr std::array R64_INT_CANDIDATES
        {
            ImageFormat::R64_Int,
            ImageFormat::R64G64_Int,
            ImageFormat::R64G64B64_Int,
            ImageFormat::R64G64B64A64_Int
        };

        constexpr std::array R64_UINT_CANDIDATES
        {
            ImageFormat::R64_UInt,
            ImageFormat::R64G64_UInt,
            ImageFormat::R64G64B64_UInt,
            ImageFormat::R64G64B64A64_UInt
        };

        constexpr std::array R64_FLOAT_CANDIDATES
        {
            ImageFormat::R64_Float,
            ImageFormat::R64G64_Float,
            ImageFormat::R64G64B64_Float,
            ImageFormat::R64G64B64A64_Float
        };

        constexpr std::array R64G64_INT_CANDIDATES
        {
            ImageFormat::R64G64_Int,
            ImageFormat::R64G64B64_Int,
            ImageFormat::R64G64B64A64_Int
        };

        constexpr std::array R64G64_UINT_CANDIDATES
        {
            ImageFormat::R64G64_UInt,
            ImageFormat::R64G64B64_UInt,
            ImageFormat::R64G64B64A64_UInt
        };

        constexpr std::array R64G64_FLOAT_CANDIDATES
        {
            ImageFormat::R64G64_Float,
            ImageFormat::R64G64B64_Float,
            ImageFormat::R64G64B64A64_Float
        };

        constexpr std::array R64G64B64_INT_CANDIDATES
        {
            ImageFormat::R64G64B64_Int,
            ImageFormat::R64G64B64A64_Int
        };

        constexpr std::array R64G64B64_UINT_CANDIDATES
        {
            ImageFormat::R64G64B64_UInt,
            ImageFormat::R64G64B64A64_UInt
        };

        constexpr std::array R64G64B64_FLOAT_CANDIDATES
        {
            ImageFormat::R64G64B64_Float,
            ImageFormat::R64G64B64A64_Float
        };

        constexpr std::array D16_UNORM_CANDIDATES
        {
            ImageFormat::D16_UNorm,
            ImageFormat::D32_Float
        };

    }

    /* -- GETTER METHODS --- */

    std::optional<ImageFormat> Device::GetSupportedImageFormat(const ImageFormat preferredFormat, const ImageUsage usage) const
    {
        // NOTE: Though looking complex and heavy, realistically, the function should return almost immediately, and a format is pretty much guaranteed to be found

        // Otherwise format must be used for just rendering, which allows us to make some compromises
        std::span<const ImageFormat> candidates = { };
        switch (preferredFormat)
        {
            case ImageFormat::Undefined:
            {
                return std::nullopt;
            }

            case ImageFormat::R8_Int:           { candidates = R8_INT_CANDIDATES;         break; }
            case ImageFormat::R8_UInt:          { candidates = R8_UINT_CANDIDATES;        break; }
            case ImageFormat::R8_Norm:          { candidates = R8_NORM_CANDIDATES;        break; }
            case ImageFormat::R8_UNorm:         { candidates = R8_UNORM_CANDIDATES;       break; }
            case ImageFormat::R8_SRGB:          { candidates = R8_SRGB_CANDIDATES;        break; }
            case ImageFormat::R8G8_Int:         { candidates = R8G8_INT_CANDIDATES;       break; }
            case ImageFormat::R8G8_UInt:        { candidates = R8G8_UINT_CANDIDATES;      break; }
            case ImageFormat::R8G8_Norm:        { candidates = R8G8_NORM_CANDIDATES;      break; }
            case ImageFormat::R8G8_UNorm:       { candidates = R8G8_UNORM_CANDIDATES;     break; }
            case ImageFormat::R8G8_SRGB:        { candidates = R8G8_SRGB_CANDIDATES;      break; }
            case ImageFormat::R8G8B8_Int:       { candidates = R8G8B8_INT_CANDIDATES;     break; }
            case ImageFormat::R8G8B8_UInt:      { candidates = R8G8B8_UINT_CANDIDATES;    break; }
            case ImageFormat::R8G8B8_Norm:      { candidates = R8G8B8_NORM_CANDIDATES;    break; }
            case ImageFormat::R8G8B8_UNorm:     { candidates = R8G8B8_UNORM_CANDIDATES;   break; }
            case ImageFormat::R8G8B8_SRGB:      { candidates = R8G8B8_SRGB_CANDIDATES;    break; }
            case ImageFormat::R8G8B8A8_Int:     { candidates = R8G8B8A8_INT_CANDIDATES;   break; }
            case ImageFormat::R8G8B8A8_UInt:    { candidates = R8G8B8A8_UINT_CANDIDATES;  break; }
            case ImageFormat::R8G8B8A8_Norm:    { candidates = R8G8B8A8_NORM_CANDIDATES;  break; }
            case ImageFormat::R8G8B8A8_UNorm:   { candidates = R8G8B8A8_UNORM_CANDIDATES; break; }
            case ImageFormat::R8G8B8A8_SRGB:    { candidates = R8G8B8A8_SRGB_CANDIDATES;  break; }

            case ImageFormat::R16_Int:              { candidates = R16_INT_CANDIDATES;            break; }
            case ImageFormat::R16_UInt:             { candidates = R16_UINT_CANDIDATES;           break; }
            case ImageFormat::R16_Norm:             { candidates = R16_NORM_CANDIDATES;           break; }
            case ImageFormat::R16_UNorm:            { candidates = R16_UNORM_CANDIDATES;          break; }
            case ImageFormat::R16_Float:            { candidates = R16_FLOAT_CANDIDATES;          break; }
            case ImageFormat::R16G16_Int:           { candidates = R16G16_INT_CANDIDATES;         break; }
            case ImageFormat::R16G16_UInt:          { candidates = R16G16_UINT_CANDIDATES;        break; }
            case ImageFormat::R16G16_Norm:          { candidates = R16G16_NORM_CANDIDATES;        break; }
            case ImageFormat::R16G16_UNorm:         { candidates = R16G16_UNORM_CANDIDATES;       break; }
            case ImageFormat::R16G16_Float:         { candidates = R16G16_FLOAT_CANDIDATES;       break; }
            case ImageFormat::R16G16B16_Int:        { candidates = R16G16B16_INT_CANDIDATES;      break; }
            case ImageFormat::R16G16B16_UInt:       { candidates = R16G16B16_UINT_CANDIDATES;     break; }
            case ImageFormat::R16G16B16_Norm:       { candidates = R16G16B16_NORM_CANDIDATES;     break; }
            case ImageFormat::R16G16B16_UNorm:      { candidates = R16G16B16_UNORM_CANDIDATES;    break; }
            case ImageFormat::R16G16B16_Float:      { candidates = R16G16B16_FLOAT_CANDIDATES;    break; }
            case ImageFormat::R16G16B16A16_Int:     { candidates = R16G16B16A16_INT_CANDIDATES;   break; }
            case ImageFormat::R16G16B16A16_UInt:    { candidates = R16G16B16A16_UINT_CANDIDATES;  break; }
            case ImageFormat::R16G16B16A16_Norm:    { candidates = R16G16B16A16_NORM_CANDIDATES;  break; }
            case ImageFormat::R16G16B16A16_UNorm:   { candidates = R16G16B16A16_UNORM_CANDIDATES; break; }
            case ImageFormat::R16G16B16A16_Float:   { candidates = R16G16B16A16_FLOAT_CANDIDATES; break; }

            case ImageFormat::R32_Int:              { candidates = R32_INT_CANDIDATES;            break; }
            case ImageFormat::R32_UInt:             { candidates = R32_UINT_CANDIDATES;           break; }
            case ImageFormat::R32_Float:            { candidates = R32_FLOAT_CANDIDATES;          break; }
            case ImageFormat::R32G32_Int:           { candidates = R32G32_INT_CANDIDATES;         break; }
            case ImageFormat::R32G32_UInt:          { candidates = R32G32_UINT_CANDIDATES;        break; }
            case ImageFormat::R32G32_Float:         { candidates = R32G32_FLOAT_CANDIDATES;       break; }
            case ImageFormat::R32G32B32_Int:        { candidates = R32G32B32_INT_CANDIDATES;      break; }
            case ImageFormat::R32G32B32_UInt:       { candidates = R32G32B32_UINT_CANDIDATES;     break; }
            case ImageFormat::R32G32B32_Float:      { candidates = R32G32B32_FLOAT_CANDIDATES;    break; }
            case ImageFormat::R32G32B32A32_Int:     { candidates = R32G32B32A32_INT_CANDIDATES;   break; }
            case ImageFormat::R32G32B32A32_UInt:    { candidates = R32G32B32A32_UINT_CANDIDATES;  break; }
            case ImageFormat::R32G32B32A32_Float:   { candidates = R32G32B32A32_FLOAT_CANDIDATES; break; }

            case ImageFormat::R64_Int:         { candidates = R64_INT_CANDIDATES;         break; }
            case ImageFormat::R64_UInt:        { candidates = R64_UINT_CANDIDATES;        break; }
            case ImageFormat::R64_Float:       { candidates = R64_FLOAT_CANDIDATES;       break; }
            case ImageFormat::R64G64_Int:      { candidates = R64G64_INT_CANDIDATES;      break; }
            case ImageFormat::R64G64_UInt:     { candidates = R64G64_UINT_CANDIDATES;     break; }
            case ImageFormat::R64G64_Float:    { candidates = R64G64_FLOAT_CANDIDATES;    break; }
            case ImageFormat::R64G64B64_Int:   { candidates = R64G64B64_INT_CANDIDATES;   break; }
            case ImageFormat::R64G64B64_UInt:  { candidates = R64G64B64_UINT_CANDIDATES;  break; }
            case ImageFormat::R64G64B64_Float: { candidates = R64G64B64_FLOAT_CANDIDATES; break; }

            case ImageFormat::D16_UNorm: { candidates = D16_UNORM_CANDIDATES; break; }

            default:
            {
                return IsImageFormatSupported(preferredFormat, usage) ? std::optional(preferredFormat) : std::nullopt;
            }
        }

        for (const ImageFormat format : candidates)
        {
            if (IsImageFormatSupported(format, usage))
            {
                // If image is to be used for memory transfers, we must make sure suitable format has same channel memory size, or risk undefined behaviour and memory faults
                if ((usage & ImageUsage::SourceMemory || usage & ImageUsage::DestinationMemory || usage & ImageUsage::Storage) && ImageFormatToChannelMemorySize(format) != ImageFormatToChannelMemorySize(preferredFormat)) continue;
                return format;
            }
        }

        return std::nullopt;
    }

    bool Device::IsFeatureEnabled(const DeviceFeatures features) const
    {
        return (GetEnabledFeatures() & features) == std::to_underlying(features);
    }

    bool Device::IsImageSamplingSupported(const ImageSampling sampling) const
    {
        return std::to_underlying(sampling) <= std::to_underlying(GetHighestImageSamplingSupported());
    }

    ImageSampling Device::GetHighestImageSamplingSupported() const
    {
        return GetLimits().highestImageSampling;
    }

    bool Device::IsSamplerAnisotropySupported(const SamplerAnisotropy anisotropy) const
    {
        return std::to_underlying(anisotropy) <= std::to_underlying(GetHighestSamplerAnisotropySupported());
    }

    SamplerAnisotropy Device::GetHighestSamplerAnisotropySupported() const
    {
        return GetLimits().highestSamplerAnisotropy;
    }

    /* --- CONVERSIONS --- */

    std::string_view DeviceResultToString(const DeviceResult result)
    {
        switch (result)
        {
            case DeviceResult::Unknown:               return "Unknown";
            case DeviceResult::Success:               return "Success";
            case DeviceResult::InvalidCreateInfo:     return "Invalid create info";
            case DeviceResult::LimitExceeded:         return "Limit exceeded";
            case DeviceResult::InsufficientRAM:       return "Insufficient RAM";
            case DeviceResult::InsufficientVRAM:      return "Insufficient VRAM";
            case DeviceResult::UnsupportedFeature:    return "Unsupported feature";
            case DeviceResult::UnsupportedFormat:     return "Unsupported format";
        }

        std::unreachable();
    }

}
