//
// Created by Nikolay Kanchevski on 11.11.24.
//

#pragma once

#include <SierraEngine/src/Assets/Textures/ImageLoader.h>

namespace SierraEngine
{

    namespace AutoImageLoader
    {
        [[nodiscard]] std::optional<LoadedImage> Load(const ImageLoadInfo& loadInfo) noexcept;
    }

}