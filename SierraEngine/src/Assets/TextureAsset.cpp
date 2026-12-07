//
// Created by Nikolay Kanchevski on 12.4.26.
//

#include "TextureAsset.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    TextureAsset::TextureAsset(const TextureAssetCreateInfo& createInfo) noexcept
        : settings(createInfo.settings)
    {
        image = createInfo.device.CreateImage({
            .name = createInfo.name,
            .dimensions = createInfo.properties.dimensions,
            .format = createInfo.properties.format,
            .levelCount = createInfo.properties.levelCount,
            .layerCount = createInfo.properties.layerCount,
            .usage = IMAGE_USAGE,
            .memoryLocation = Sierra::ImageMemoryLocation::Device
        });

        std::unique_ptr<Sierra::Buffer> stagingBuffer = createInfo.device.CreateBuffer({
            .name = SR_FORMAT("Staging Buffer of Texture [{0}]", image->GetName()),
            .memorySize = createInfo.buffer.size(),
            .usage = Sierra::BufferUsage::SourceMemory,
            .memoryLocation = Sierra::BufferMemoryLocation::Host
        });
        stagingBuffer->Write(0, createInfo.buffer);

        createInfo.commandBuffer.SynchronizeImageUsage(*image, { .previousUsage = Sierra::ImageCommandUsage::None, .nextUsage = Sierra::ImageCommandUsage::MemoryWrite, .levelCount = createInfo.properties.levelCount, .layerCount = createInfo.properties.layerCount });

        // Copy levels of every layer, which buffer holds one after another
        const uint32 blockSize = Sierra::ImageFormatToBlockSize(createInfo.properties.format);
        const uint32 blockMemorySize = Sierra::ImageFormatToBlockMemorySize(createInfo.properties.format);

        uint64 sourceOffset = 0;
        for (uint32 layer = 0; layer < createInfo.properties.layerCount; layer++)
        {
            for (uint32 level = 0; level < createInfo.properties.levelCount; level++)
            {
                const uint32 width = glm::max(1U, createInfo.properties.dimensions.width >> level);
                const uint32 height = glm::max(1U, createInfo.properties.dimensions.height >> level);
                createInfo.commandBuffer.CopyBufferToImage(*stagingBuffer, *image, { .sourceOffset = sourceOffset, .level = level, .layer = layer, .pixelRange = { width, height, 1 } });

                sourceOffset += static_cast<uint64>((width + blockSize - 1) / blockSize) * ((height + blockSize - 1) / blockSize) * blockMemorySize;
            }
        }

        createInfo.commandBuffer.SynchronizeImageUsage(*image, { .previousUsage = Sierra::ImageCommandUsage::MemoryWrite, .nextUsage = Sierra::ImageCommandUsage::GraphicsRead, .levelCount = createInfo.properties.levelCount, .layerCount = createInfo.properties.layerCount });
        createInfo.destructionScheduler.QueueResource(std::move(stagingBuffer));
    }

}
