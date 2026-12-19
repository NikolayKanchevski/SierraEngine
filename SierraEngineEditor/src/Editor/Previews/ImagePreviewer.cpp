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

        const std::optional<LoadedImage> convertedImage = ImageConverter::Convert({ .image = previewInfo.image, .format = *format });
        if (!convertedImage.has_value()) return std::nullopt;

        std::unique_ptr<Sierra::Image> image = nullptr;
        if (commandFrame.device.CreateImage({
            .name = "Image Preview",
            .dimensions = { previewInfo.image.dimensions.width, previewInfo.image.dimensions.height },
            .format = *format,
            .usage = USAGE
        }, image) != Sierra::DeviceResult::Success)
            return std::nullopt;
        commandFrame.commandBuffer.SynchronizeImageUsage(*image, { .nextUsage = Sierra::ImageCommandUsage::DeviceWrite });

        std::unique_ptr<Sierra::Buffer> stagingBuffer = nullptr;
        if (commandFrame.device.CreateBuffer({
            .name = "Image Preview Staging Buffer",
            .memorySize = convertedImage->buffer.size(),
            .usage = Sierra::BufferUsage::SourceMemory,
            .memoryLocation = Sierra::BufferMemoryLocation::Host
        }, stagingBuffer) != Sierra::DeviceResult::Success)
            return std::nullopt;
        stagingBuffer->Write(0, convertedImage->buffer);

        commandFrame.commandBuffer.CopyBufferToImage(*stagingBuffer, *image, { .pixelRange = {image->GetWidth(), image->GetHeight(), image->GetDepth() } });
        commandFrame.destructionScheduler.QueueResource(std::move(stagingBuffer));

        commandFrame.commandBuffer.SynchronizeImageUsage(*image, { .previousUsage = Sierra::ImageCommandUsage::DeviceWrite, .nextUsage = Sierra::ImageCommandUsage::GraphicsRead });

        ImagePreview preview
        {
            .image = std::move(image)
        };

        return preview;
    }

}
