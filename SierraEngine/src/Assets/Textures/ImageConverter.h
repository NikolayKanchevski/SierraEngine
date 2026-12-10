//
// Created by Nikolay Kanchevski on 29.12.24.
//

#pragma once

#include "ImageLoader.h"

namespace SierraEngine
{

    struct ImageConvertInfo
    {
        const LoadedImage& image;
        Sierra::ImageFormat format = Sierra::ImageFormat::Undefined;
    };

    namespace ImageConverter
    {
        /* --- POLLING METHODS --- */
        [[nodiscard]] SIERRA_ENGINE_API std::optional<LoadedImage> Convert(const ImageConvertInfo& convertInfo);
    }

}
