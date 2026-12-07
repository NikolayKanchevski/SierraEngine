//
// Created by Nikolay Kanchevski on 18.07.24.
//

#pragma once

#include <Sierra/src/Rendering/Image.h>
#include <Sierra/src/Utilities/Stream.h>

#include "../../Core/API.h"

namespace SierraEngine
{

    struct ImageTranscodeInfo
    {
        Sierra::Stream& stream;
        Sierra::ImageFormat format = Sierra::ImageFormat::Undefined;
    };

    struct TranscodedImage
    {
        Sierra::Dimensions2D dimensions = { };

        uint32 levelCount = 0;
        uint32 layerCount = 0;

        std::vector<uint8> buffer = { };
    };

    class SIERRA_ENGINE_API ImageTranscoder
    {
    public:
        /* --- POLLING METHODS --- */
        [[nodiscard]] virtual std::optional<TranscodedImage> Transcode(const ImageTranscodeInfo& transcodeInfo) const = 0;

        /* --- COPY SEMANTICS --- */
        ImageTranscoder(const ImageTranscoder&) = delete;
        ImageTranscoder& operator=(const ImageTranscoder&) = delete;

        /* --- DESTRUCTOR --- */
        virtual ~ImageTranscoder() noexcept = default;

    protected:
        /* --- CONSTRUCTORS --- */
        ImageTranscoder() noexcept = default;

        /* --- MOVE SEMANTICS --- */
        ImageTranscoder(ImageTranscoder&&) noexcept = default;
        ImageTranscoder& operator=(ImageTranscoder&&) noexcept = default;

    };

}
