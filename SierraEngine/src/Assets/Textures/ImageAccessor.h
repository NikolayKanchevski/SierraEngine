//
// Created by Nikolay Kanchevski on 10.10.25.
//

#pragma once

#include "ImageLoader.h"

namespace SierraEngine
{

    namespace ImageAccessor
    {
        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<f64x4> ReadPixel(const LoadedImage& image, u32x2 coordinate);
        [[nodiscard]] bool WritePixel(LoadedImage& image, u32x2 coordinate, f64x4 color);
    }

}