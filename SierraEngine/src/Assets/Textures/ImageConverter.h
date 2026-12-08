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

    class SIERRA_ENGINE_API ImageConverter
    {
    public:
        /* --- CONSTRUCTORS --- */
        ImageConverter() = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] LoadedImage Convert(const ImageConvertInfo& convertInfo) const;

    };

}
