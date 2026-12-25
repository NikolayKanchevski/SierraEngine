//
// Created by Nikolay Kanchevski on 11.12.23.
//

#pragma once

#include "Image.h"
#include "Buffer.h"
#include "RenderPass.h"
#include "Framebuffer.h"
#include "ComputePipeline.h"
#include "GraphicsPipeline.h"
#include "RenderingResource.h"
#include "../Utilities/TimeStep.h"

namespace Sierra
{

    enum class CommandResult : u8
    {
        Unknown,
        Success,
        NotRecording,
        AlreadyRecording,
        RenderPassActive,
        RenderPassInactive,
        PipelineNotBound,
        IndexBufferNotBound,
        RegionMismatch,
        InvalidValue,
        InvalidRange,
        UsageMismatch,
        LimitExceeded,
        InsufficientHostMemory,
        InsufficientDeviceMemory
    };

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API std::string_view CommandResultToString(CommandResult result);

    enum class BufferCommandUsage : u8
    {
        None,
        DeviceRead,
        DeviceWrite,
        VertexRead,
        IndexRead,
        IndirectRead,
        GraphicsRead,
        GraphicsWrite,
        ComputeRead,
        ComputeWrite,
        HostRead,
        HostWrite
    };

    enum class ImageCommandUsage : u8
    {
        None,
        DeviceRead,
        DeviceWrite,
        ColorRead,
        ColorWrite,
        DepthRead,
        DepthWrite,
        GraphicsRead,
        GraphicsWrite,
        ComputeRead,
        ComputeWrite,
        HostRead,
        HostWrite,
        Present
    };

    struct CommandBufferCreateInfo
    {
        std::string_view name = "Command Buffer";
    };

    struct BufferSynchronizeInfo
    {
        BufferCommandUsage previousUsage = BufferCommandUsage::None;
        BufferCommandUsage nextUsage = BufferCommandUsage::None;

        u64 offset = 0;
        u64 memorySize = 0;
    };

    struct ImageSynchronizeInfo
    {
        ImageCommandUsage previousUsage = ImageCommandUsage::None;
        ImageCommandUsage nextUsage = ImageCommandUsage::None;

        u32 baseLevel = 0;
        u32 levelCount = 1;

        u32 baseLayer = 0;
        u32 layerCount = 1;
    };

    struct BufferToBufferCopyInfo
    {
        u64 sourceOffset = 0;
        u64 destinationOffset = 0;
        u64 memorySize = 0;
    };

    struct BufferToImageCopyInfo
    {
        u64 sourceOffset = 0;
        u32 level = 0;
        u32 layer = 0;
        u32x3 destinationPixelOffset = { 0, 0, 0 };
        Dimensions3D pixelRange = { 0, 1, 1 };
    };

    struct ImageToBufferCopyInfo
    {
        u32 level = 0;
        u32 layer = 0;
        u32x3 pixelOffset = { 0, 0, 0 };
        Dimensions3D pixelRange = { 0, 1, 1 };

        u64 destinationOffset = 0;
    };

    struct TimestampRegion
    {
        std::string name = { };
        TimeStep duration = { }; // GPU time from the start of the first pass within the region, to the end of the last one
    };

    class SIERRA_API CommandBuffer : public virtual RenderingResource
    {
    public:
        /* --- POLLING METHODS --- */
        // First failed command of a recording is logged, and every later one returns its result without recording, as does End()
        [[nodiscard]] virtual CommandResult Begin();
        [[nodiscard]] virtual CommandResult End();

        virtual CommandResult SynchronizeBufferUsage(const Buffer& buffer, const BufferSynchronizeInfo& synchronizeInfo);
        virtual CommandResult SynchronizeImageUsage(const Image& image, const ImageSynchronizeInfo& synchronizeInfo);

        virtual CommandResult CopyBufferToBuffer(const Buffer& sourceBuffer, const Buffer& destinationBuffer, const BufferToBufferCopyInfo& copyInfo);
        virtual CommandResult CopyBufferToImage(const Buffer& buffer, const Image& image, const BufferToImageCopyInfo& copyInfo);
        virtual CommandResult CopyImageToBuffer(const Image& image, const Buffer& buffer, const ImageToBufferCopyInfo& copyInfo);
        virtual CommandResult GenerateMipMapsForImage(const Image& image);

        virtual CommandResult PushConstants(std::span<const u8> buffer);

        template<ShaderDataType T>
        CommandResult PushConstantsAs(const T& t)
        {
            return PushConstants({ reinterpret_cast<const u8*>(&t), sizeof(T) });
        }

        virtual CommandResult BeginRenderPass(const RenderPass& renderPass, const Framebuffer& framebuffer);
        virtual CommandResult BeginNextSubpass();
        virtual CommandResult EndRenderPass();

        virtual CommandResult SetScissor(u32x4 scissor);

        virtual CommandResult BindPipeline(const GraphicsPipeline& graphicsPipeline);
        virtual CommandResult BindVertexBuffer(const Buffer& vertexBuffer, u64 offset);
        virtual CommandResult BindIndexBuffer(const Buffer& indexBuffer, u64 offset);

        virtual CommandResult Draw(u32 vertexCount, u64 vertexOffset, u32 firstInstance = 0);
        virtual CommandResult DrawIndexed(u32 indexCount, u64 indexOffset, u64 vertexOffset, u32 firstInstance = 0);

        // Commands are read from the buffer one after another, starting at the offset (as many as the draw count)
        virtual CommandResult DrawIndirect(const Buffer& buffer, u64 offset, u32 drawCount);
        virtual CommandResult DrawIndexedIndirect(const Buffer& buffer, u64 offset, u32 drawCount);

        virtual CommandResult BindPipeline(const ComputePipeline& computePipeline);
        virtual CommandResult Dispatch(u32x3 workGroupCount);

        virtual CommandResult BeginDebugRegion(std::string_view regionName, f32x4 color);
        virtual CommandResult InsertDebugMarker(std::string_view markerName, f32x4 color);
        virtual CommandResult EndDebugRegion();

        virtual CommandResult BeginTimestampRegion(std::string_view regionName);
        virtual CommandResult EndTimestampRegion();

        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual std::span<const TimestampRegion> GetTimestampRegions() const = 0;

    protected:
        /* --- CONSTANTS --- */
        constexpr static u32 MAX_TIMESTAMP_REGION_COUNT = 16;
        constexpr static u32 MAX_TIMESTAMP_QUERY_COUNT = MAX_TIMESTAMP_REGION_COUNT * 2;

        /* --- CONSTRUCTORS --- */
        CommandBuffer() = default;

        /* --- POLLING METHODS --- */
        CommandResult Fail(CommandResult result, std::string_view command, std::string_view reason = { });

    private:
        CommandResult firstError = CommandResult::Success;

        [[nodiscard]] virtual bool IsRecording() const = 0;

        [[nodiscard]] virtual const RenderPass* GetCurrentRenderPass() const = 0;
        [[nodiscard]] virtual u32 GetCurrentSubpass() const = 0;

        [[nodiscard]] virtual const GraphicsPipeline* GetCurrentGraphicsPipeline() const = 0;
        [[nodiscard]] virtual const ComputePipeline* GetCurrentComputePipeline() const = 0;
        [[nodiscard]] virtual const Buffer* GetCurrentIndexBuffer() const = 0;

        [[nodiscard]] virtual bool IsWithinDebugRegion() const = 0;
        [[nodiscard]] virtual bool IsWithinTimestampRegion() const = 0;

        [[nodiscard]] virtual u32 GetRecordedTimestampRegionCount() const = 0;

    };

}
