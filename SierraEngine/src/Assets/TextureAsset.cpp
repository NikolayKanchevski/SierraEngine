//
// Created by Nikolay Kanchevski on 12.4.26.
//

#include "TextureAsset.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    TextureAsset::TextureAsset(const TextureAssetCreateInfo& createInfo)
        : settings(createInfo.settings)
    {
        APP_THROW_IF(createInfo.device.CreateImage({
            .name = createInfo.name,
            .dimensions = createInfo.properties.dimensions,
            .format = createInfo.properties.format,
            .levelCount = createInfo.properties.levelCount,
            .layerCount = createInfo.properties.layerCount,
            .usage = IMAGE_USAGE,
            .memoryLocation = Sierra::ImageMemoryLocation::Device
        }, image) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError(SR_FORMAT("Could not create image of texture [{0}]", createInfo.name)));

        std::unique_ptr<Sierra::Buffer> stagingBuffer = nullptr;
        APP_THROW_IF(createInfo.device.CreateBuffer({
            .name = SR_FORMAT("Staging Buffer of Texture [{0}]", image->GetName()),
            .memorySize = createInfo.buffer.size(),
            .usage = Sierra::BufferUsage::SourceMemory,
            .memoryLocation = Sierra::BufferMemoryLocation::Host
        }, stagingBuffer) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError(SR_FORMAT("Could not create staging buffer of texture [{0}]", image->GetName())));
        stagingBuffer->Write(0, createInfo.buffer);

        createInfo.commandBuffer.SynchronizeImageUsage(*image, { .previousUsage = Sierra::ImageCommandUsage::None, .nextUsage = Sierra::ImageCommandUsage::DeviceWrite, .levelCount = createInfo.properties.levelCount, .layerCount = createInfo.properties.layerCount });

        // Copy levels of every layer, which buffer holds one after another
        const u32 blockSize = Sierra::ImageFormatToBlockSize(createInfo.properties.format);
        const u32 blockMemorySize = Sierra::ImageFormatToBlockMemorySize(createInfo.properties.format);

        u64 sourceOffset = 0;
        for (u32 layer = 0; layer < createInfo.properties.layerCount; layer++)
        {
            for (u32 level = 0; level < createInfo.properties.levelCount; level++)
            {
                const u32 width = glm::max(1U, createInfo.properties.dimensions.width >> level);
                const u32 height = glm::max(1U, createInfo.properties.dimensions.height >> level);
                createInfo.commandBuffer.CopyBufferToImage(*stagingBuffer, *image, { .sourceOffset = sourceOffset, .level = level, .layer = layer, .pixelRange = { width, height, 1 } });

                sourceOffset += static_cast<u64>((width + blockSize - 1) / blockSize) * ((height + blockSize - 1) / blockSize) * blockMemorySize;
            }
        }

        createInfo.commandBuffer.SynchronizeImageUsage(*image, { .previousUsage = Sierra::ImageCommandUsage::DeviceWrite, .nextUsage = Sierra::ImageCommandUsage::GraphicsRead, .levelCount = createInfo.properties.levelCount, .layerCount = createInfo.properties.layerCount });
        createInfo.destructionScheduler.QueueResource(std::move(stagingBuffer));
    }

}
