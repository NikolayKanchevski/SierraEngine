//
// Created by Nikolay Kanchevski on 11.11.24.
//

#pragma once

#include <SierraEngine/src/Assets/Textures/ImageLoader.h>

namespace SierraEngine
{

    class STBImageLoader final : public ImageLoader
    {
    public:
        /* --- CONSTRUCTORS --- */
        STBImageLoader() = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<LoadedImage> Load(const ImageLoadInfo& loadInfo) const override;

    };

}