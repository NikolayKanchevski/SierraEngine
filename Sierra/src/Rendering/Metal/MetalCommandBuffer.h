//
// Created by Nikolay Kanchevski on 12.12.23.
//

#pragma once

#if !defined(__OBJC__)
    namespace Sierra
    {
        using MTLCommandBuffer = void;
        using MTLRenderStages = ulong;
    }
#endif

#include "../CommandBuffer.h"
#include "MetalResource.h"

#include "MetalDevice.h"
#include "MetalQueue.h"
#include "MetalBuffer.h"
#include "MetalGraphicsPipeline.h"
#include "MetalComputePipeline.h"
#include "MetalRenderPass.h"
#include "MetalFramebuffer.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API MTLRenderStages BufferCommandUsageToRenderStages(BufferCommandUsage bufferCommandUsage) noexcept;
    [[nodiscard]] SIERRA_API MTLRenderStages ImageCommandUsageToRenderStages(ImageCommandUsage imageCommandUsage) noexcept;

    class SIERRA_API MetalCommandBuffer final : public CommandBuffer, public MetalResource
    {
    public:
        /* --- CONSTRUCTORS --- */
        MetalCommandBuffer(const MetalQueue& queue, const CommandBufferCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        CommandResult Begin() override;
        CommandResult End() override;

        CommandResult SynchronizeBufferUsage(const Buffer& buffer, const BufferSynchronizeInfo& synchronizeInfo) override;
        CommandResult SynchronizeImageUsage(const Image& image, const ImageSynchronizeInfo& synchronizeInfo) override;

        CommandResult CopyBufferToBuffer(const Buffer& sourceBuffer, const Buffer& destinationBuffer, const BufferToBufferCopyInfo& copyInfo) override;
        CommandResult CopyBufferToImage(const Buffer& sourceBuffer, const Image& destinationImage, const BufferToImageCopyInfo& copyInfo) override;
        CommandResult CopyImageToBuffer(const Image& sourceImage, const Buffer& destinationBuffer, const ImageToBufferCopyInfo& copyInfo) override;
        CommandResult GenerateMipMapsForImage(const Image& image) override;

        CommandResult PushConstants(std::span<const uint8> buffer) override;

        CommandResult BeginRenderPass(const RenderPass& renderPass, const Framebuffer& framebuffer) override;
        CommandResult BeginNextSubpass() override;
        CommandResult EndRenderPass() override;

        CommandResult SetScissor(Vector4UInt scissor) override;

        CommandResult BindPipeline(const GraphicsPipeline& graphicsPipeline) override;
        CommandResult BindVertexBuffer(const Buffer& vertexBuffer, uint64 offset) override;
        CommandResult BindIndexBuffer(const Buffer& indexBuffer, uint64 offset) override;

        CommandResult Draw(uint32 vertexCount, uint64 vertexOffset) override;
        CommandResult DrawIndexed(uint32 indexCount, uint64 indexOffset, uint64 vertexOffset) override;

        CommandResult BindPipeline(const ComputePipeline& computePipeline) override;
        CommandResult Dispatch(Vector3UInt workGroupSize) override;

        CommandResult BeginDebugRegion(std::string_view regionName, Color32 color) override;
        CommandResult InsertDebugMarker(std::string_view markerName, Color32 color) override;
        CommandResult EndDebugRegion() override;

        CommandResult BeginTimestampRegion(std::string_view regionName) override;
        CommandResult EndTimestampRegion() override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::span<const TimestampRegion> GetTimestampRegions() const noexcept override { return timestampRegions; }

        [[nodiscard]] id<MTLCommandBuffer> GetMetalCommandBuffer() const noexcept { return commandBuffer; }
        [[nodiscard]] const MetalQueue& GetQueue() const noexcept { return *queue; }
        [[nodiscard]] uint64 GetCompletionSemaphoreSignalValue() const noexcept { return completionSemaphoreSignalValue; }

        /* --- COPY SEMANTICS --- */
        MetalCommandBuffer(const MetalCommandBuffer&) = delete;
        MetalCommandBuffer& operator=(const MetalCommandBuffer&) = delete;

        /* --- MOVE SEMANTICS --- */
        MetalCommandBuffer(MetalCommandBuffer&&) noexcept = default;
        MetalCommandBuffer& operator=(MetalCommandBuffer&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~MetalCommandBuffer() noexcept override;

    private:
        const MetalQueue* queue = nullptr;

        id<MTLCommandBuffer> commandBuffer = nil;
        bool recording = false;

        friend class MetalQueue;
        mutable uint64 completionSemaphoreSignalValue = 0; // Only ever set by the queue it is submitted to (none until first submitted)

        #if !defined(__OBJC__)
            using MTLRenderCommandEncoder = void;
            using MTLComputeCommandEncoder = void;
            using MTLBlitCommandEncoder = void;
            using MTLCounterSampleBuffer = void;
        #endif

        id<MTLRenderCommandEncoder> currentRenderEncoder = nil;
        id<MTLComputeCommandEncoder> currentComputeEncoder = nil;
        id<MTLBlitCommandEncoder> currentBlitEncoder = nil;

        bool debugRegionBegan = false;

        // NOTE: Apple GPUs can only sample timestamps at the boundaries of the stages of encoders, so every encoder begun within a region samples its start and end, and the region spans
        // from the earliest to the latest of those samples (the sample buffer is only created if the device supports such sampling, otherwise regions are validated, but never measured)
        constexpr static uint32 TIMESTAMP_SAMPLE_BUFFER_SIZE = 256;
        id<MTLCounterSampleBuffer> timestampSampleBuffer = nil;
        uint32 timestampSampleCount = 0; // Used within the current recording

        struct RecordedTimestampRegion
        {
            std::string name = { };
            uint32 firstSample = 0;
            uint32 sampleCount = 0;
            bool complete = true; // Whether every encoder within it was sampled (it is not measured once samples run out)
        };
        std::vector<RecordedTimestampRegion> recordedTimestampRegions = { };
        bool timestampRegionBegan = false;

        // GPU ticks are converted to nanoseconds by comparing how far both clocks advanced from the beginning of a recording to when its samples are read back
        uint64 recordingBeginCPUTimestamp = 0;
        uint64 recordingBeginGPUTimestamp = 0;
        uint64 recordingBeginSemaphoreSignalValue = 0; // Completion value as of beginning, which only changes if the recording was submitted

        std::vector<TimestampRegion> timestampRegions = { }; // Of the last recording to have finished executing

        uint32 currentSubpass = 0;
        const MetalRenderPass* currentRenderPass = nullptr;
        const MetalFramebuffer* currentFramebuffer = nullptr;

        const MetalGraphicsPipeline* currentGraphicsPipeline = nullptr;
        const MetalComputePipeline* currentComputePipeline = nullptr;

        uint64 initialVertexBufferOffset = 0;
        const MetalBuffer* currentVertexBuffer = nullptr;

        uint64 initialIndexBufferOffset = 0;
        const MetalBuffer* currentIndexBuffer = nullptr;

        void UpdateBlitEncoder();
        void BeginSubpassEncoder();

        // Each updates the encoder fence of the device before ending its encoder, so that encoders begun afterwards wait for it (and unbinds the pipeline bound within it, if any)
        void EndRenderEncoder();
        void EndComputeEncoder();
        void EndBlitEncoder();

        // Encoders already wait for all encoded before them, so this only orders work within the current one
        void SynchronizeWithinEncoder(const MTLResource* resource, uint64 afterRenderStages, uint64 beforeRenderStages);

        // Reserves consecutive samples for an encoder about to be begun, if it is within a timestamp region (returns whether it should sample at all)
        [[nodiscard]] bool ReserveTimestampSamples(uint32 sampleCount, uint32& outFirstSample);
        void ReadTimestampRegions();

        [[nodiscard]] bool IsRecording() const noexcept override { return recording; }

        [[nodiscard]] const RenderPass* GetCurrentRenderPass() const noexcept override { return currentRenderPass; }
        [[nodiscard]] uint32 GetCurrentSubpass() const noexcept override { return currentSubpass; }
        [[nodiscard]] const GraphicsPipeline* GetCurrentGraphicsPipeline() const noexcept override { return currentGraphicsPipeline; }
        [[nodiscard]] const ComputePipeline* GetCurrentComputePipeline() const noexcept override { return currentComputePipeline; }
        [[nodiscard]] const Buffer* GetCurrentIndexBuffer() const noexcept override { return currentIndexBuffer; }

        [[nodiscard]] bool IsWithinDebugRegion() const noexcept override { return debugRegionBegan; }
        [[nodiscard]] bool IsWithinTimestampRegion() const noexcept override { return timestampRegionBegan; }
        [[nodiscard]] uint32 GetRecordedTimestampRegionCount() const noexcept override { return static_cast<uint32>(recordedTimestampRegions.size()); }

    };

}
