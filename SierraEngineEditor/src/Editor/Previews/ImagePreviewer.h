//
// Created by Nikolay Kanchevski on 13.10.25.
//

#pragma once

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
        [[nodiscard]] std::optional<ImagePreview> Preview(const DrawFrame& drawFrame, const ImagePreviewInfo& previewInfo);
    }

}