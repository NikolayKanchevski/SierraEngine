//
// Created by Nikolay Kanchevski on 13.10.25.
//

#include "ImagePreviewer.h"

#include <SierraEngine/src/Assets/Textures/ImageConverter.h>

#include "../../../../Sierra/src/srpch.h"

namespace SierraEngine
{

    /* --- POLLING METHODS --- */

    std::optional<ImagePreview> ImagePreviewer::Preview(const CommandFrame& commandFrame, const ImagePreviewInfo& previewInfo)
    {
        constexpr Sierra::ImageUsage USAGE = Sierra::ImageUsage::DestinationMemory | Sierra::ImageUsage::Sample;
        const std::optional<Sierra::ImageFormat> format = commandFrame.device.GetSupportedImageFormat(previewInfo.image.format, USAGE);

        if (!format.has_value())
        {
            APP_WARNING("Device [{0}] cannot create image preview, as no suitable format is supported", commandFrame.device.GetName());
            return std::nullopt;
        }

        const ImageConverter converter = { };
        const LoadedImage convertedImage = converter.Convert({ .image = previewInfo.image, .format = format.value() });

        std::unique_ptr<Sierra::Image> image = commandFrame.device.CreateImage({
            .name = "Image Preview",
            .dimensions = { previewInfo.image.dimensions.width, previewInfo.image.dimensions.height },
            .format = format.value(),
            .usage = USAGE
        });
        commandFrame.commandBuffer.SynchronizeImageUsage(*image, { .nextUsage = Sierra::ImageCommandUsage::MemoryWrite });

        std::unique_ptr<Sierra::Buffer> stagingBuffer = commandFrame.device.CreateBuffer({
            .name = "Image Preview Staging Buffer",
            .memorySize = convertedImage.buffer.size(),
            .usage = Sierra::BufferUsage::SourceMemory,
            .memoryLocation = Sierra::BufferMemoryLocation::Host
        });
        stagingBuffer->Write(0, convertedImage.buffer);

        commandFrame.commandBuffer.CopyBufferToImage(*stagingBuffer, *image, { .pixelRange = {image->GetWidth(), image->GetHeight(), image->GetDepth() } });
        commandFrame.destructionScheduler.QueueResource(std::move(stagingBuffer));

        commandFrame.commandBuffer.SynchronizeImageUsage(*image, { .previousUsage = Sierra::ImageCommandUsage::MemoryWrite, .nextUsage = Sierra::ImageCommandUsage::GraphicsRead });

        ImagePreview preview
        {
            .image = std::move(image)
        };

        return preview;
    }

}
