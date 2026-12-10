//
// Created by Nikolay Kanchevski on 29.12.24.
//

#include "ImageConverter.h"

#include "ImageAccessor.h"

namespace SierraEngine
{

    /* --- POLLING METHODS --- */

    std::optional<LoadedImage> ImageConverter::Convert(const ImageConvertInfo& convertInfo)
    {
        if (convertInfo.format == convertInfo.image.format)
        {
            return convertInfo.image;
        }

        if (Sierra::ImageFormatToBlockSize(convertInfo.image.format) > 1 || Sierra::ImageFormatToBlockSize(convertInfo.format) > 1)
        {
            APP_WARNING("Could not convert image, as neither its format nor the one to convert to may be compressed");
            return std::nullopt;
        }

        const u8 originalChannelCount = Sierra::ImageFormatToChannelCount(convertInfo.image.format);
        const u8 channelCount = ImageFormatToChannelCount(convertInfo.format);

        auto convertedImage = LoadedImage({ .dimensions = convertInfo.image.dimensions, .format = convertInfo.format });
        convertedImage.buffer.resize(convertedImage.dimensions.width * convertedImage.dimensions.height * Sierra::ImageFormatToBlockMemorySize(convertedImage.format));

        for (size x = 0; x < convertInfo.image.dimensions.width; x++)
        {
            for (size y = 0; y < convertInfo.image.dimensions.height; y++)
            {
                std::optional<f64x4> color = ImageAccessor::ReadPixel(convertInfo.image, { x, y });
                if (!color.has_value()) return std::nullopt;

                color->w += (channelCount >= 4 && channelCount > originalChannelCount) * (1.0 - color->w);
                if (!ImageAccessor::WritePixel(convertedImage, { x, y }, *color)) return std::nullopt;
            }
        }

        return convertedImage;
    }

}
