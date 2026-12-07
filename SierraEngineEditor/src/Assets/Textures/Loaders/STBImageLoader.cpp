//
// Created by Nikolay Kanchevski on 11.11.24.
//

#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO
#define STBI_NO_PIC
#define STBI_NO_PNM
#define STBI_NO_TGA
#include <stb_image.h>

#include "STBImageLoader.h"

namespace SierraEngine
{

    /* --- POLLING METHODS --- */

    std::optional<LoadedImage> STBImageLoader::Load(const ImageLoadInfo& loadInfo) const noexcept
    {
        int width, height, channelCount;
        if (stbi_info_from_memory(loadInfo.buffer.data(), static_cast<int>(loadInfo.buffer.size_bytes()), &width, &height, &channelCount) != 1)
        {
            return std::nullopt;
        }

        const bool isHDR = static_cast<bool>(stbi_is_hdr_from_memory(loadInfo.buffer.data(), static_cast<int>(loadInfo.buffer.size_bytes())));
        const bool is16Bit = static_cast<bool>(stbi_is_16_bit_from_memory(loadInfo.buffer.data(), static_cast<int>(loadInfo.buffer.size_bytes())));

        int channelLoadCount = channelCount;
        switch (loadInfo.loadChannels)
        {
            case ImageLoadChannels::R:          { channelLoadCount = 1; break; }
            case ImageLoadChannels::RG:         { channelLoadCount = 2; break; }
            case ImageLoadChannels::RGB:        { channelLoadCount = 3; break; }
            case ImageLoadChannels::RGBA:       { channelLoadCount = 4; break; }
            default:                            break;
        }

        // Load HDR images as floats, so their values above one are kept
        const stbi_uc* const memory = reinterpret_cast<const stbi_uc*>(loadInfo.buffer.data());
        const int memorySize = static_cast<int>(loadInfo.buffer.size_bytes());

        void* loadedBuffer = nullptr;
        if (isHDR)          loadedBuffer = stbi_loadf_from_memory(memory, memorySize, &width, &height, &channelCount, channelLoadCount);
        else if (is16Bit)   loadedBuffer = stbi_load_16_from_memory(memory, memorySize, &width, &height, &channelCount, channelLoadCount);
        else                loadedBuffer = stbi_load_from_memory(memory, memorySize, &width, &height, &channelCount, channelLoadCount);

        const std::unique_ptr<void, void(*)(void*)> stbiBuffer = { loadedBuffer, stbi_image_free };
        if (stbiBuffer == nullptr)
        {
            APP_WARNING("Failed to STB load image! Error: {0}.", stbi_failure_reason());
            return std::nullopt;
        }

        Sierra::ImageFormat format = Sierra::ImageFormat::Undefined;
        if (isHDR)
        {
            switch (channelLoadCount)
            {
                case 1:         { format = Sierra::ImageFormat::R32_Float;          break; }
                case 2:         { format = Sierra::ImageFormat::R32G32_Float;       break; }
                case 3:         { format = Sierra::ImageFormat::R32G32B32_Float;    break; }
                case 4:         { format = Sierra::ImageFormat::R32G32B32A32_Float; break; }
                default:        break;
            }
        }
        else
        {
            switch (channelLoadCount)
            {
                case 1:         { format = is16Bit ? Sierra::ImageFormat::R16_UNorm          : Sierra::ImageFormat::R8_UNorm;       break; }
                case 2:         { format = is16Bit ? Sierra::ImageFormat::R16G16_UNorm       : Sierra::ImageFormat::R8G8_UNorm;     break; }
                case 3:         { format = is16Bit ? Sierra::ImageFormat::R16G16B16_UNorm    : Sierra::ImageFormat::R8G8B8_UNorm;   break; }
                case 4:         { format = is16Bit ? Sierra::ImageFormat::R16G16B16A16_UNorm : Sierra::ImageFormat::R8G8B8A8_UNorm; break; }
                default:        break;
            }
        }

        const size channelMemorySize = isHDR ? sizeof(float32) : (is16Bit ? sizeof(uint16) : sizeof(uint8));
        std::vector<uint8> buffer(width * height * channelLoadCount * channelMemorySize);
        std::memcpy(buffer.data(), stbiBuffer.get(), buffer.size());

        LoadedImage image
        {
            .dimensions = { static_cast<uint32>(width), static_cast<uint32>(height) },
            .format = format,
            .buffer = std::move(buffer)
        };

        return image;
    }

}