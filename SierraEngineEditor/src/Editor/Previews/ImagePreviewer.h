//
// Created by Nikolay Kanchevski on 13.10.25.
//

#pragma once

#include <SierraEngine/src/Assets/Textures/ImageLoader.h>
#include <SierraEngine/src/Rendering/CommandFrame.h>

namespace SierraEngine
{

    struct ImagePreviewInfo
    {
        const LoadedImage& image;
    };

    struct ImagePreview
    {
        std::unique_ptr<Sierra::Image> image = nullptr; // Drawn through its sampled image index
    };

    namespace ImagePreviewer
    {
        [[nodiscard]] std::optional<ImagePreview> Preview(const CommandFrame& commandFrame, const ImagePreviewInfo& previewInfo);
    }

}