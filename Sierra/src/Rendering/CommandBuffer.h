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

    enum class CommandResult : uint8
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
        BackendMismatch,
        LimitExceeded,
        InsufficientRAM,
        InsufficientVRAM
    };

    enum class BufferCommandUsage : uint8
    {
        None,
        DeviceRead,
        DeviceWrite,
        VertexRead,
        IndexRead,
        GraphicsRead,
        GraphicsWrite,
        ComputeRead,
        ComputeWrite,
        HostRead,
        HostWrite
    };

    enum class ImageCommandUsage : uint8
    {
        None,
        MemoryRead,
        MemoryWrite,
        ColorRead,
        ColorWrite,
        DepthRead,
        DepthWrite,
        GraphicsRead,
        GraphicsWrite,
        ComputeRead,
        ComputeWrite,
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

        uint64 offset = 0;
        uint64 memorySize = 0;
    };

    struct ImageSynchronizeInfo
    {
        ImageCommandUsage previousUsage = ImageCommandUsage::None;
        ImageCommandUsage nextUsage = ImageCommandUsage::None;

        uint32 baseLevel = 0;
        uint32 levelCount = 1;

        uint32 baseLayer = 0;
        uint32 layerCount = 1;
    };

    struct BufferToBufferCopyInfo
    {
        uint64 sourceOffset = 0;
        uint64 destinationOffset = 0;
        uint64 memorySize = 0;
    };

    struct BufferToImageCopyInfo
    {
        uint64 sourceOffset = 0;
        uint32 level = 0;
        uint32 layer = 0;
        Vector3UInt destinationPixelOffset = { 0, 0, 0 };
        Dimensions3D pixelRange = { 0, 1, 1 };
    };

    struct ImageToBufferCopyInfo
    {
        uint32 level = 0;
        uint32 layer = 0;
        Vector3UInt pixelOffset = { 0, 0, 0 };
        Dimensions3D pixelRange = { 0, 1, 1 };

        uint64 destinationOffset = 0;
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
        virtual CommandResult Begin();
        virtual CommandResult End();

        virtual CommandResult SynchronizeBufferUsage(const Buffer& buffer, const BufferSynchronizeInfo& synchronizeInfo);
        virtual CommandResult SynchronizeImageUsage(const Image& image, const ImageSynchronizeInfo& synchronizeInfo);

        virtual CommandResult CopyBufferToBuffer(const Buffer& sourceBuffer, const Buffer& destinationBuffer, const BufferToBufferCopyInfo& copyInfo);
        virtual CommandResult CopyBufferToImage(const Buffer& buffer, const Image& image, const BufferToImageCopyInfo& copyInfo);
        virtual CommandResult CopyImageToBuffer(const Image& image, const Buffer& buffer, const ImageToBufferCopyInfo& copyInfo);
        virtual CommandResult GenerateMipMapsForImage(const Image& image);

        virtual CommandResult PushConstants(std::span<const uint8> buffer);

        template<typename T>
        CommandResult PushConstantsAs(const T& t)
        {
            return PushConstants({ reinterpret_cast<const uint8*>(&t), sizeof(T) });
        }

        virtual CommandResult BeginRenderPass(const RenderPass& renderPass, const Framebuffer& framebuffer);
        virtual CommandResult BeginNextSubpass();
        virtual CommandResult EndRenderPass();

        virtual CommandResult SetScissor(Vector4UInt scissor);

        virtual CommandResult BindPipeline(const GraphicsPipeline& graphicsPipeline);
        virtual CommandResult BindVertexBuffer(const Buffer& vertexBuffer, uint64 offset);
        virtual CommandResult BindIndexBuffer(const Buffer& indexBuffer, uint64 offset);

        virtual CommandResult Draw(uint32 vertexCount, uint64 vertexOffset);
        virtual CommandResult DrawIndexed(uint32 indexCount, uint64 indexOffset, uint64 vertexOffset);

        virtual CommandResult BindPipeline(const ComputePipeline& computePipeline);
        virtual CommandResult Dispatch(Vector3UInt workGroupSize);

        virtual CommandResult BeginDebugRegion(std::string_view regionName, Color32 color);
        virtual CommandResult InsertDebugMarker(std::string_view markerName, Color32 color);
        virtual CommandResult EndDebugRegion();

        virtual CommandResult BeginTimestampRegion(std::string_view regionName);
        virtual CommandResult EndTimestampRegion();

        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual std::span<const TimestampRegion> GetTimestampRegions() const noexcept = 0;

        /* --- COPY SEMANTICS --- */
        CommandBuffer(const CommandBuffer&) = delete;
        CommandBuffer& operator=(const CommandBuffer&) = delete;

        /* --- DESTRUCTOR --- */
        ~CommandBuffer() noexcept override = default;

    protected:
        /* --- CONSTANTS --- */
        constexpr static uint32 MAX_TIMESTAMP_REGION_COUNT = 16;
        constexpr static uint32 MAX_TIMESTAMP_QUERY_COUNT = MAX_TIMESTAMP_REGION_COUNT * 2;

        /* --- CONSTRUCTORS --- */
        explicit CommandBuffer(const CommandBufferCreateInfo& createInfo);

        /* --- MOVE SEMANTICS --- */
        CommandBuffer(CommandBuffer&&) noexcept = default;
        CommandBuffer& operator=(CommandBuffer&&) noexcept = default;

    private:
        [[nodiscard]] virtual bool IsRecording() const noexcept = 0;

        [[nodiscard]] virtual const RenderPass* GetCurrentRenderPass() const noexcept = 0;
        [[nodiscard]] virtual uint32 GetCurrentSubpass() const noexcept = 0;
        [[nodiscard]] virtual const GraphicsPipeline* GetCurrentGraphicsPipeline() const noexcept = 0;
        [[nodiscard]] virtual const ComputePipeline* GetCurrentComputePipeline() const noexcept = 0;
        [[nodiscard]] virtual const Buffer* GetCurrentIndexBuffer() const noexcept = 0;

        [[nodiscard]] virtual bool IsWithinDebugRegion() const noexcept = 0;
        [[nodiscard]] virtual bool IsWithinTimestampRegion() const noexcept = 0;

        [[nodiscard]] virtual uint32 GetRecordedTimestampRegionCount() const noexcept = 0;

    };

}
