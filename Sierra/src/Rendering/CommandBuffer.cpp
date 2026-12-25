//
// Created by Nikolay Kanchevski on 11.12.23.
//

#include "CommandBuffer.h"

#include "Device.h"
#include "Shaders/DrawIndirect.slang"

namespace Sierra
{

    namespace
    {
        // Host access depends on where a buffer's memory lives, not on its usage, so it is always allowed here
        [[nodiscard]] bool BufferUsageAllowsCommandUsage(const BufferUsage usage, const BufferCommandUsage commandUsage)
        {
            switch (commandUsage)
            {
                case BufferCommandUsage::None:
                case BufferCommandUsage::HostRead:
                case BufferCommandUsage::HostWrite:         return true;
                case BufferCommandUsage::DeviceRead:        return usage & BufferUsage::SourceMemory;
                case BufferCommandUsage::DeviceWrite:       return usage & BufferUsage::DestinationMemory;
                case BufferCommandUsage::VertexRead:        return usage & BufferUsage::Vertex;
                case BufferCommandUsage::IndexRead:         return usage & BufferUsage::Index;
                case BufferCommandUsage::IndirectRead:      return usage & BufferUsage::Indirect;
                case BufferCommandUsage::GraphicsRead:
                case BufferCommandUsage::ComputeRead:       return usage & (BufferUsage::Uniform | BufferUsage::Storage);
                case BufferCommandUsage::GraphicsWrite:
                case BufferCommandUsage::ComputeWrite:      return usage & BufferUsage::Storage;
            }

            std::unreachable();
        }
    }

    /* --- CONVERSIONS --- */

    std::string_view CommandResultToString(const CommandResult result)
    {
        switch (result)
        {
            case CommandResult::Unknown:                        return "Unknown";
            case CommandResult::Success:                        return "Success";
            case CommandResult::NotRecording:                   return "Not recording";
            case CommandResult::AlreadyRecording:               return "Already recording";
            case CommandResult::RenderPassActive:               return "Render pass active";
            case CommandResult::RenderPassInactive:             return "Render pass inactive";
            case CommandResult::PipelineNotBound:               return "Pipeline not bound";
            case CommandResult::IndexBufferNotBound:            return "Index buffer not bound";
            case CommandResult::RegionMismatch:                 return "Region mismatch";
            case CommandResult::InvalidValue:                   return "Invalid value";
            case CommandResult::InvalidRange:                   return "Invalid range";
            case CommandResult::UsageMismatch:                  return "Usage mismatch";
            case CommandResult::LimitExceeded:                  return "Limit exceeded";
            case CommandResult::InsufficientHostMemory:         return "Insufficient Host Memory";
            case CommandResult::InsufficientDeviceMemory:       return "Insufficient Device Memory";
        }

        std::unreachable();
    }

    /* --- POLLING METHODS --- */

    CommandResult CommandBuffer::Begin()
    {
        if (IsRecording())
            return Fail(CommandResult::AlreadyRecording, "Begin");

        firstError = CommandResult::Success;

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::End()
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "End");

        if (GetCurrentRenderPass() != nullptr)
            return Fail(CommandResult::RenderPassActive, "End");

        if (IsWithinDebugRegion() || IsWithinTimestampRegion())
            return Fail(CommandResult::RegionMismatch, "End");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::SynchronizeBufferUsage(const Buffer& buffer, const BufferSynchronizeInfo& synchronizeInfo)
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "SynchronizeBufferUsage");

        if (synchronizeInfo.nextUsage == BufferCommandUsage::None || synchronizeInfo.memorySize == 0)
            return Fail(CommandResult::InvalidValue, "SynchronizeBufferUsage");

        if (synchronizeInfo.offset + synchronizeInfo.memorySize > buffer.GetMemorySize())
            return Fail(CommandResult::InvalidRange, "SynchronizeBufferUsage");

        if (!BufferUsageAllowsCommandUsage(buffer.GetUsage(), synchronizeInfo.previousUsage) || !BufferUsageAllowsCommandUsage(buffer.GetUsage(), synchronizeInfo.nextUsage))
            return Fail(CommandResult::UsageMismatch, "SynchronizeBufferUsage", SR_FORMAT("buffer [{0}] was not created with a usage that allows its previous or next command usage", buffer.GetName()));

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::SynchronizeImageUsage(const Image& image, const ImageSynchronizeInfo& synchronizeInfo)
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "SynchronizeImageUsage");

        if (synchronizeInfo.nextUsage == ImageCommandUsage::None || synchronizeInfo.levelCount == 0 || synchronizeInfo.layerCount == 0)
            return Fail(CommandResult::InvalidValue, "SynchronizeImageUsage");

        if (synchronizeInfo.baseLevel + synchronizeInfo.levelCount > image.GetLevelCount() || synchronizeInfo.baseLayer + synchronizeInfo.layerCount > image.GetLayerCount())
            return Fail(CommandResult::InvalidRange, "SynchronizeImageUsage");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::CopyBufferToBuffer(const Buffer& sourceBuffer, const Buffer& destinationBuffer, const BufferToBufferCopyInfo& copyInfo)
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "CopyBufferToBuffer");

        if (GetCurrentRenderPass() != nullptr)
            return Fail(CommandResult::RenderPassActive, "CopyBufferToBuffer");

        if (copyInfo.memorySize == 0)
            return Fail(CommandResult::InvalidValue, "CopyBufferToBuffer");

        if (!(sourceBuffer.GetUsage() & BufferUsage::SourceMemory))
            return Fail(CommandResult::UsageMismatch, "CopyBufferToBuffer", SR_FORMAT("source buffer [{0}] was not created with [BufferUsage::SourceMemory]", sourceBuffer.GetName()));

        if (!(destinationBuffer.GetUsage() & BufferUsage::DestinationMemory))
            return Fail(CommandResult::UsageMismatch, "CopyBufferToBuffer", SR_FORMAT("destination buffer [{0}] was not created with [BufferUsage::DestinationMemory]", destinationBuffer.GetName()));

        if (copyInfo.sourceOffset + copyInfo.memorySize > sourceBuffer.GetMemorySize() || copyInfo.destinationOffset + copyInfo.memorySize > destinationBuffer.GetMemorySize())
            return Fail(CommandResult::InvalidRange, "CopyBufferToBuffer");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::CopyBufferToImage(const Buffer& buffer, const Image& image, const BufferToImageCopyInfo& copyInfo)
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "CopyBufferToImage");

        if (GetCurrentRenderPass() != nullptr)
            return Fail(CommandResult::RenderPassActive, "CopyBufferToImage");

        if (copyInfo.pixelRange.width == 0 || copyInfo.pixelRange.height == 0 || copyInfo.pixelRange.depth == 0)
            return Fail(CommandResult::InvalidValue, "CopyBufferToImage");

        if (!(buffer.GetUsage() & BufferUsage::SourceMemory))
            return Fail(CommandResult::UsageMismatch, "CopyBufferToImage", SR_FORMAT("buffer [{0}] was not created with [BufferUsage::SourceMemory]", buffer.GetName()));

        if (copyInfo.sourceOffset >= buffer.GetMemorySize() || copyInfo.level >= image.GetLevelCount() || copyInfo.layer >= image.GetLayerCount())
            return Fail(CommandResult::InvalidRange, "CopyBufferToImage");

        // Every level is half the size of the one before it (but never less than a single pixel)
        const Dimensions3D levelDimensions = { glm::max(1U, image.GetWidth() >> copyInfo.level), glm::max(1U, image.GetHeight() >> copyInfo.level), glm::max(1U, image.GetDepth() >> copyInfo.level) };
        if (copyInfo.destinationPixelOffset.x + copyInfo.pixelRange.width > levelDimensions.width || copyInfo.destinationPixelOffset.y + copyInfo.pixelRange.height > levelDimensions.height || copyInfo.destinationPixelOffset.z + copyInfo.pixelRange.depth > levelDimensions.depth)
            return Fail(CommandResult::InvalidRange, "CopyBufferToImage");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::CopyImageToBuffer(const Image& image, const Buffer& buffer, const ImageToBufferCopyInfo& copyInfo)
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "CopyImageToBuffer");

        if (GetCurrentRenderPass() != nullptr)
            return Fail(CommandResult::RenderPassActive, "CopyImageToBuffer");

        if (copyInfo.pixelRange.width == 0 || copyInfo.pixelRange.height == 0 || copyInfo.pixelRange.depth == 0)
            return Fail(CommandResult::InvalidValue, "CopyImageToBuffer");

        if (!(buffer.GetUsage() & BufferUsage::DestinationMemory))
            return Fail(CommandResult::UsageMismatch, "CopyImageToBuffer", SR_FORMAT("buffer [{0}] was not created with [BufferUsage::DestinationMemory]", buffer.GetName()));

        if (copyInfo.level >= image.GetLevelCount() || copyInfo.layer >= image.GetLayerCount())
            return Fail(CommandResult::InvalidRange, "CopyImageToBuffer");

        // Every level is half the size of the one before it (but never less than a single pixel)
        const Dimensions3D levelDimensions = { glm::max(1U, image.GetWidth() >> copyInfo.level), glm::max(1U, image.GetHeight() >> copyInfo.level), glm::max(1U, image.GetDepth() >> copyInfo.level) };
        if (copyInfo.pixelOffset.x + copyInfo.pixelRange.width > levelDimensions.width || copyInfo.pixelOffset.y + copyInfo.pixelRange.height > levelDimensions.height || copyInfo.pixelOffset.z + copyInfo.pixelRange.depth > levelDimensions.depth)
            return Fail(CommandResult::InvalidRange, "CopyImageToBuffer");

        // Copied pixels must start at a whole block (and at a multiple of four bytes for depth)
        const u64 offsetAlignment = IsImageFormatDepth(image.GetFormat()) ? 4 : ImageFormatToBlockMemorySize(image.GetFormat());
        if (copyInfo.destinationOffset % offsetAlignment != 0)
            return Fail(CommandResult::InvalidValue, "CopyImageToBuffer");

        if (copyInfo.destinationOffset + ImageFormatToBlockMemorySize(image.GetFormat()) * copyInfo.pixelRange.width * copyInfo.pixelRange.height * copyInfo.pixelRange.depth > buffer.GetMemorySize())
            return Fail(CommandResult::InvalidRange, "CopyImageToBuffer");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::GenerateMipMapsForImage(const Image&)
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "GenerateMipMapsForImage");

        if (GetCurrentRenderPass() != nullptr)
            return Fail(CommandResult::RenderPassActive, "GenerateMipMapsForImage");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::PushConstants(const std::span<const u8> buffer)
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "PushConstants");

        if (GetCurrentGraphicsPipeline() == nullptr && GetCurrentComputePipeline() == nullptr)
            return Fail(CommandResult::PipelineNotBound, "PushConstants");

        if (buffer.empty())
            return Fail(CommandResult::InvalidValue, "PushConstants");

        if (buffer.size() > DeviceLimits::maxPushConstantSize)
            return Fail(CommandResult::LimitExceeded, "PushConstants");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::BeginRenderPass(const RenderPass&, const Framebuffer&)
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "BeginRenderPass");

        if (GetCurrentRenderPass() != nullptr)
            return Fail(CommandResult::RenderPassActive, "BeginRenderPass");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::BeginNextSubpass()
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "BeginNextSubpass");

        if (GetCurrentRenderPass() == nullptr)
            return Fail(CommandResult::RenderPassInactive, "BeginNextSubpass");

        if (GetCurrentSubpass() + 1 >= GetCurrentRenderPass()->GetSubpassCount())
            return Fail(CommandResult::InvalidRange, "BeginNextSubpass");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::EndRenderPass()
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "EndRenderPass");

        if (GetCurrentRenderPass() == nullptr)
            return Fail(CommandResult::RenderPassInactive, "EndRenderPass");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::SetScissor(const u32x4)
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "SetScissor");

        if (GetCurrentRenderPass() == nullptr)
            return Fail(CommandResult::RenderPassInactive, "SetScissor");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::BindPipeline(const GraphicsPipeline&)
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "BindPipeline");

        if (GetCurrentRenderPass() == nullptr)
            return Fail(CommandResult::RenderPassInactive, "BindPipeline");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::BindVertexBuffer(const Buffer& vertexBuffer, const u64 offset)
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "BindVertexBuffer");

        if (!(vertexBuffer.GetUsage() & BufferUsage::Vertex))
            return Fail(CommandResult::UsageMismatch, "BindVertexBuffer", SR_FORMAT("buffer [{0}] was not created with [BufferUsage::Vertex]", vertexBuffer.GetName()));

        if (offset >= vertexBuffer.GetMemorySize())
            return Fail(CommandResult::InvalidRange, "BindVertexBuffer");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::BindIndexBuffer(const Buffer& indexBuffer, const u64 offset)
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "BindIndexBuffer");

        if (!(indexBuffer.GetUsage() & BufferUsage::Index))
            return Fail(CommandResult::UsageMismatch, "BindIndexBuffer", SR_FORMAT("buffer [{0}] was not created with [BufferUsage::Index]", indexBuffer.GetName()));

        if (offset >= indexBuffer.GetMemorySize())
            return Fail(CommandResult::InvalidRange, "BindIndexBuffer");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::Draw(const u32 vertexCount, const u64, const u32)
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "Draw");

        // NOTE: Graphics pipelines can only be bound within render passes, and are unbound once their subpass ends
        if (GetCurrentGraphicsPipeline() == nullptr)
            return Fail(CommandResult::PipelineNotBound, "Draw");

        if (vertexCount == 0)
            return Fail(CommandResult::InvalidValue, "Draw");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::DrawIndexed(const u32 indexCount, const u64 indexOffset, const u64, const u32)
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "DrawIndexed");

        if (GetCurrentGraphicsPipeline() == nullptr)
            return Fail(CommandResult::PipelineNotBound, "DrawIndexed");

        if (GetCurrentIndexBuffer() == nullptr)
            return Fail(CommandResult::IndexBufferNotBound, "DrawIndexed");

        if (indexCount == 0)
            return Fail(CommandResult::InvalidValue, "DrawIndexed");

        // Indices are always 32-bit
        if (indexOffset * sizeof(u32) >= GetCurrentIndexBuffer()->GetMemorySize())
            return Fail(CommandResult::InvalidRange, "DrawIndexed");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::DrawIndirect(const Buffer& buffer, const u64 offset, const u32 drawCount)
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "DrawIndirect");

        if (GetCurrentGraphicsPipeline() == nullptr)
            return Fail(CommandResult::PipelineNotBound, "DrawIndirect");

        if (!(buffer.GetUsage() & BufferUsage::Indirect))
            return Fail(CommandResult::UsageMismatch, "DrawIndirect", SR_FORMAT("buffer [{0}] was not created with [BufferUsage::Indirect]", buffer.GetName()));

        if (offset % 4 != 0 || drawCount == 0)
            return Fail(CommandResult::InvalidValue, "DrawIndirect");

        if (offset + static_cast<u64>(drawCount) * sizeof(DrawIndirectCommandData) > buffer.GetMemorySize())
            return Fail(CommandResult::InvalidRange, "DrawIndirect");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::DrawIndexedIndirect(const Buffer& buffer, const u64 offset, const u32 drawCount)
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "DrawIndexedIndirect");

        if (GetCurrentGraphicsPipeline() == nullptr)
            return Fail(CommandResult::PipelineNotBound, "DrawIndexedIndirect");

        if (GetCurrentIndexBuffer() == nullptr)
            return Fail(CommandResult::IndexBufferNotBound, "DrawIndexedIndirect");

        if (!(buffer.GetUsage() & BufferUsage::Indirect))
            return Fail(CommandResult::UsageMismatch, "DrawIndexedIndirect", SR_FORMAT("buffer [{0}] was not created with [BufferUsage::Indirect]", buffer.GetName()));

        if (offset % 4 != 0 || drawCount == 0)
            return Fail(CommandResult::InvalidValue, "DrawIndexedIndirect");

        if (offset + static_cast<u64>(drawCount) * sizeof(DrawIndexedIndirectCommandData) > buffer.GetMemorySize())
            return Fail(CommandResult::InvalidRange, "DrawIndexedIndirect");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::BindPipeline(const ComputePipeline&)
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "BindPipeline");

        if (GetCurrentRenderPass() != nullptr)
            return Fail(CommandResult::RenderPassActive, "BindPipeline");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::Dispatch(const u32x3 workGroupCount)
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "Dispatch");

        if (GetCurrentComputePipeline() == nullptr)
            return Fail(CommandResult::PipelineNotBound, "Dispatch");

        if (workGroupCount.x == 0 || workGroupCount.y == 0 || workGroupCount.z == 0)
            return Fail(CommandResult::InvalidValue, "Dispatch");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::BeginDebugRegion(const std::string_view regionName, const f32x4)
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "BeginDebugRegion");

        if (IsWithinDebugRegion())
            return Fail(CommandResult::RegionMismatch, "BeginDebugRegion");

        if (regionName.empty())
            return Fail(CommandResult::InvalidValue, "BeginDebugRegion");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::InsertDebugMarker(const std::string_view markerName, const f32x4)
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "InsertDebugMarker");

        if (markerName.empty())
            return Fail(CommandResult::InvalidValue, "InsertDebugMarker");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::EndDebugRegion()
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "EndDebugRegion");

        if (!IsWithinDebugRegion())
            return Fail(CommandResult::RegionMismatch, "EndDebugRegion");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::BeginTimestampRegion(const std::string_view regionName)
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "BeginTimestampRegion");

        // NOTE: Metal can only sample timestamps at the boundaries of encoders, so regions can only be begun and ended outside of render passes, and cannot be nested
        if (GetCurrentRenderPass() != nullptr)
            return Fail(CommandResult::RenderPassActive, "BeginTimestampRegion");

        if (IsWithinTimestampRegion())
            return Fail(CommandResult::RegionMismatch, "BeginTimestampRegion");

        if (regionName.empty())
            return Fail(CommandResult::InvalidValue, "BeginTimestampRegion");

        if (GetRecordedTimestampRegionCount() >= MAX_TIMESTAMP_REGION_COUNT)
            return Fail(CommandResult::LimitExceeded, "BeginTimestampRegion");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::EndTimestampRegion()
    {
        if (firstError != CommandResult::Success)
            return firstError;

        if (!IsRecording())
            return Fail(CommandResult::NotRecording, "EndTimestampRegion");

        if (GetCurrentRenderPass() != nullptr)
            return Fail(CommandResult::RenderPassActive, "EndTimestampRegion");

        if (!IsWithinTimestampRegion())
            return Fail(CommandResult::RegionMismatch, "EndTimestampRegion");

        return CommandResult::Success;
    }

    CommandResult CommandBuffer::Fail(const CommandResult result, const std::string_view command, const std::string_view reason)
    {
        if (reason.empty()) SR_ERROR("Could not record [{0}] in command buffer [{1}]: {2}", command, GetName(), CommandResultToString(result));
        else SR_ERROR("Could not record [{0}] in command buffer [{1}]: {2} ({3})", command, GetName(), CommandResultToString(result), reason);

        if (firstError == CommandResult::Success) firstError = result;
        return result;
    }

}
