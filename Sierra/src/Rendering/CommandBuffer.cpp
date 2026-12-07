//
// Created by Nikolay Kanchevski on 11.12.23.
//

#include "CommandBuffer.h"

#include "Device.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    CommandBuffer::CommandBuffer(const CommandBufferCreateInfo& createInfo)
    {
        SR_THROW_IF(createInfo.name.empty(), InvalidValueError("Cannot create command buffer, as specified name must not be empty"));
    }

    /* --- POLLING METHODS --- */

    CommandResult CommandBuffer::Begin()
    {
        if (IsRecording())
            return CommandResult::AlreadyRecording;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::End()
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (GetCurrentRenderPass() != nullptr)
            return CommandResult::RenderPassActive;

        if (IsWithinDebugRegion() || IsWithinTimestampRegion())
            return CommandResult::RegionMismatch;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::SynchronizeBufferUsage(const Buffer& buffer, const BufferSynchronizeInfo& synchronizeInfo)
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (buffer.GetBackendType() != GetBackendType())
            return CommandResult::BackendMismatch;

        if (synchronizeInfo.nextUsage == BufferCommandUsage::None || synchronizeInfo.memorySize == 0)
            return CommandResult::InvalidValue;

        if (synchronizeInfo.offset + synchronizeInfo.memorySize > buffer.GetMemorySize())
            return CommandResult::InvalidRange;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::SynchronizeImageUsage(const Image& image, const ImageSynchronizeInfo& synchronizeInfo)
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (image.GetBackendType() != GetBackendType())
            return CommandResult::BackendMismatch;

        if (synchronizeInfo.nextUsage == ImageCommandUsage::None || synchronizeInfo.levelCount == 0 || synchronizeInfo.layerCount == 0)
            return CommandResult::InvalidValue;

        if (synchronizeInfo.baseLevel + synchronizeInfo.levelCount > image.GetLevelCount() || synchronizeInfo.baseLayer + synchronizeInfo.layerCount > image.GetLayerCount())
            return CommandResult::InvalidRange;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::CopyBufferToBuffer(const Buffer& sourceBuffer, const Buffer& destinationBuffer, const BufferToBufferCopyInfo& copyInfo)
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (sourceBuffer.GetBackendType() != GetBackendType() || destinationBuffer.GetBackendType() != GetBackendType())
            return CommandResult::BackendMismatch;

        if (GetCurrentRenderPass() != nullptr)
            return CommandResult::RenderPassActive;

        if (copyInfo.memorySize == 0)
            return CommandResult::InvalidValue;

        if (copyInfo.sourceOffset + copyInfo.memorySize > sourceBuffer.GetMemorySize() || copyInfo.destinationOffset + copyInfo.memorySize > destinationBuffer.GetMemorySize())
            return CommandResult::InvalidRange;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::CopyBufferToImage(const Buffer& buffer, const Image& image, const BufferToImageCopyInfo& copyInfo)
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (buffer.GetBackendType() != GetBackendType() || image.GetBackendType() != GetBackendType())
            return CommandResult::BackendMismatch;

        if (GetCurrentRenderPass() != nullptr)
            return CommandResult::RenderPassActive;

        if (copyInfo.pixelRange.width == 0 || copyInfo.pixelRange.height == 0 || copyInfo.pixelRange.depth == 0)
            return CommandResult::InvalidValue;

        if (copyInfo.sourceOffset >= buffer.GetMemorySize() || copyInfo.level >= image.GetLevelCount() || copyInfo.layer >= image.GetLayerCount())
            return CommandResult::InvalidRange;

        // Every level is half the size of the one before it (but never less than a single pixel)
        const Dimensions3D levelDimensions = { glm::max(1U, image.GetWidth() >> copyInfo.level), glm::max(1U, image.GetHeight() >> copyInfo.level), glm::max(1U, image.GetDepth() >> copyInfo.level) };
        if (copyInfo.destinationPixelOffset.x + copyInfo.pixelRange.width > levelDimensions.width || copyInfo.destinationPixelOffset.y + copyInfo.pixelRange.height > levelDimensions.height || copyInfo.destinationPixelOffset.z + copyInfo.pixelRange.depth > levelDimensions.depth)
            return CommandResult::InvalidRange;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::CopyImageToBuffer(const Image& image, const Buffer& buffer, const ImageToBufferCopyInfo& copyInfo)
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (buffer.GetBackendType() != GetBackendType() || image.GetBackendType() != GetBackendType())
            return CommandResult::BackendMismatch;

        if (GetCurrentRenderPass() != nullptr)
            return CommandResult::RenderPassActive;

        if (copyInfo.pixelRange.width == 0 || copyInfo.pixelRange.height == 0 || copyInfo.pixelRange.depth == 0)
            return CommandResult::InvalidValue;

        if (copyInfo.level >= image.GetLevelCount() || copyInfo.layer >= image.GetLayerCount())
            return CommandResult::InvalidRange;

        // Every level is half the size of the one before it (but never less than a single pixel)
        const Dimensions3D levelDimensions = { glm::max(1U, image.GetWidth() >> copyInfo.level), glm::max(1U, image.GetHeight() >> copyInfo.level), glm::max(1U, image.GetDepth() >> copyInfo.level) };
        if (copyInfo.pixelOffset.x + copyInfo.pixelRange.width > levelDimensions.width || copyInfo.pixelOffset.y + copyInfo.pixelRange.height > levelDimensions.height || copyInfo.pixelOffset.z + copyInfo.pixelRange.depth > levelDimensions.depth)
            return CommandResult::InvalidRange;

        // Copied pixels must start at a whole block (and at a multiple of four bytes for depth)
        const uint64 offsetAlignment = IsImageFormatDepth(image.GetFormat()) ? 4 : ImageFormatToBlockMemorySize(image.GetFormat());
        if (copyInfo.destinationOffset % offsetAlignment != 0)
            return CommandResult::InvalidValue;

        if (copyInfo.destinationOffset + ImageFormatToBlockMemorySize(image.GetFormat()) * copyInfo.pixelRange.width * copyInfo.pixelRange.height * copyInfo.pixelRange.depth > buffer.GetMemorySize())
            return CommandResult::InvalidRange;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::GenerateMipMapsForImage(const Image& image)
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (image.GetBackendType() != GetBackendType())
            return CommandResult::BackendMismatch;

        if (GetCurrentRenderPass() != nullptr)
            return CommandResult::RenderPassActive;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::PushConstants(const std::span<const uint8> buffer)
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (GetCurrentGraphicsPipeline() == nullptr && GetCurrentComputePipeline() == nullptr)
            return CommandResult::PipelineNotBound;

        if (buffer.empty())
            return CommandResult::InvalidValue;

        if (buffer.size() > Device::MAX_PUSH_CONSTANT_SIZE)
            return CommandResult::LimitExceeded;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::BeginRenderPass(const RenderPass& renderPass, const Framebuffer& framebuffer)
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (renderPass.GetBackendType() != GetBackendType() || framebuffer.GetBackendType() != GetBackendType())
            return CommandResult::BackendMismatch;

        if (GetCurrentRenderPass() != nullptr)
            return CommandResult::RenderPassActive;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::BeginNextSubpass()
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (GetCurrentRenderPass() == nullptr)
            return CommandResult::RenderPassInactive;

        if (GetCurrentSubpass() + 1 >= GetCurrentRenderPass()->GetSubpassCount())
            return CommandResult::InvalidRange;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::EndRenderPass()
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (GetCurrentRenderPass() == nullptr)
            return CommandResult::RenderPassInactive;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::SetScissor(const Vector4UInt scissor)
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (GetCurrentRenderPass() == nullptr)
            return CommandResult::RenderPassInactive;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::BindPipeline(const GraphicsPipeline& graphicsPipeline)
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (graphicsPipeline.GetBackendType() != GetBackendType())
            return CommandResult::BackendMismatch;

        if (GetCurrentRenderPass() == nullptr)
            return CommandResult::RenderPassInactive;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::BindVertexBuffer(const Buffer& vertexBuffer, const uint64 offset)
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (vertexBuffer.GetBackendType() != GetBackendType())
            return CommandResult::BackendMismatch;

        if (offset >= vertexBuffer.GetMemorySize())
            return CommandResult::InvalidRange;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::BindIndexBuffer(const Buffer& indexBuffer, const uint64 offset)
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (indexBuffer.GetBackendType() != GetBackendType())
            return CommandResult::BackendMismatch;

        if (offset >= indexBuffer.GetMemorySize())
            return CommandResult::InvalidRange;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::Draw(const uint32 vertexCount, const uint64 vertexOffset)
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        // NOTE: Graphics pipelines can only be bound within render passes, and are unbound once their subpass ends
        if (GetCurrentGraphicsPipeline() == nullptr)
            return CommandResult::PipelineNotBound;

        if (vertexCount == 0)
            return CommandResult::InvalidValue;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::DrawIndexed(const uint32 indexCount, const uint64 indexOffset, const uint64 vertexOffset)
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (GetCurrentGraphicsPipeline() == nullptr)
            return CommandResult::PipelineNotBound;

        if (GetCurrentIndexBuffer() == nullptr)
            return CommandResult::IndexBufferNotBound;

        if (indexCount == 0)
            return CommandResult::InvalidValue;

        // Indices are always 32-bit
        if (indexOffset * sizeof(uint32) >= GetCurrentIndexBuffer()->GetMemorySize())
            return CommandResult::InvalidRange;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::BindPipeline(const ComputePipeline& computePipeline)
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (computePipeline.GetBackendType() != GetBackendType())
            return CommandResult::BackendMismatch;

        if (GetCurrentRenderPass() != nullptr)
            return CommandResult::RenderPassActive;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::Dispatch(const Vector3UInt workGroupSize)
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (GetCurrentComputePipeline() == nullptr)
            return CommandResult::PipelineNotBound;

        if (workGroupSize.x == 0 || workGroupSize.y == 0 || workGroupSize.z == 0)
            return CommandResult::InvalidValue;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::BeginDebugRegion(const std::string_view regionName, const Color32 color)
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (IsWithinDebugRegion())
            return CommandResult::RegionMismatch;

        if (regionName.empty())
            return CommandResult::InvalidValue;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::InsertDebugMarker(const std::string_view markerName, const Color32 color)
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (markerName.empty())
            return CommandResult::InvalidValue;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::EndDebugRegion()
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (!IsWithinDebugRegion())
            return CommandResult::RegionMismatch;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::BeginTimestampRegion(const std::string_view regionName)
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        // NOTE: Metal can only sample timestamps at the boundaries of encoders, so regions can only be begun and ended outside of render passes, and cannot be nested
        if (GetCurrentRenderPass() != nullptr)
            return CommandResult::RenderPassActive;

        if (IsWithinTimestampRegion())
            return CommandResult::RegionMismatch;

        if (regionName.empty())
            return CommandResult::InvalidValue;

        if (GetRecordedTimestampRegionCount() >= MAX_TIMESTAMP_REGION_COUNT)
            return CommandResult::LimitExceeded;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::EndTimestampRegion()
    {
        if (!IsRecording())
            return CommandResult::NotRecording;

        if (GetCurrentRenderPass() != nullptr)
            return CommandResult::RenderPassActive;

        if (!IsWithinTimestampRegion())
            return CommandResult::RegionMismatch;

        return CommandResult::Success;
    }

}
