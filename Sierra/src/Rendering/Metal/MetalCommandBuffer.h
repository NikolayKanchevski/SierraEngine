//
// Created by Nikolay Kanchevski on 12.12.23.
//

#pragma once

#if !defined(__OBJC__)
    namespace Sierra
    {
        using MTLCommandBuffer = void;
        using MTLRenderStages = unsigned long;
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
    [[nodiscard]] SIERRA_API MTLRenderStages BufferCommandUsageToRenderStages(BufferCommandUsage bufferCommandUsage);
    [[nodiscard]] SIERRA_API MTLRenderStages ImageCommandUsageToRenderStages(ImageCommandUsage imageCommandUsage);

    class SIERRA_API MetalCommandBuffer final : public CommandBuffer, public MetalResource
    {
    public:
        /* --- POLLING METHODS --- */
        [[nodiscard]] CommandResult Begin() override;
        [[nodiscard]] CommandResult End() override;

        CommandResult SynchronizeBufferUsage(const Buffer& buffer, const BufferSynchronizeInfo& synchronizeInfo) override;
        CommandResult SynchronizeImageUsage(const Image& image, const ImageSynchronizeInfo& synchronizeInfo) override;

        CommandResult CopyBufferToBuffer(const Buffer& sourceBuffer, const Buffer& destinationBuffer, const BufferToBufferCopyInfo& copyInfo) override;
        CommandResult CopyBufferToImage(const Buffer& sourceBuffer, const Image& destinationImage, const BufferToImageCopyInfo& copyInfo) override;
        CommandResult CopyImageToBuffer(const Image& sourceImage, const Buffer& destinationBuffer, const ImageToBufferCopyInfo& copyInfo) override;
        CommandResult GenerateMipMapsForImage(const Image& image) override;

        CommandResult PushConstants(std::span<const u8> buffer) override;

        CommandResult BeginRenderPass(const RenderPass& renderPass, const Framebuffer& framebuffer) override;
        CommandResult BeginNextSubpass() override;
        CommandResult EndRenderPass() override;

        CommandResult SetScissor(u32x4 scissor) override;

        CommandResult BindPipeline(const GraphicsPipeline& graphicsPipeline) override;
        CommandResult BindVertexBuffer(const Buffer& vertexBuffer, u64 offset) override;
        CommandResult BindIndexBuffer(const Buffer& indexBuffer, u64 offset) override;

        CommandResult Draw(u32 vertexCount, u64 vertexOffset, u32 firstInstance) override;
        CommandResult DrawIndexed(u32 indexCount, u64 indexOffset, u64 vertexOffset, u32 firstInstance) override;
        CommandResult DrawIndirect(const Buffer& buffer, u64 offset, u32 drawCount) override;
        CommandResult DrawIndexedIndirect(const Buffer& buffer, u64 offset, u32 drawCount) override;

        CommandResult BindPipeline(const ComputePipeline& computePipeline) override;
        CommandResult Dispatch(u32x3 workGroupCount) override;

        CommandResult BeginDebugRegion(std::string_view regionName, f32x4 color) override;
        CommandResult InsertDebugMarker(std::string_view markerName, f32x4 color) override;
        CommandResult EndDebugRegion() override;

        CommandResult BeginTimestampRegion(std::string_view regionName) override;
        CommandResult EndTimestampRegion() override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::span<const TimestampRegion> GetTimestampRegions() const override { return timestampRegions; }

        [[nodiscard]] id<MTLCommandBuffer> GetMetalCommandBuffer() const { return commandBuffer; }
        [[nodiscard]] const MetalQueue& GetQueue() const { return *queue; }
        [[nodiscard]] const MetalSemaphoreValue& GetCompletionSemaphoreValue() const { return completionSemaphoreValue; }

        /* --- DESTRUCTOR --- */
        ~MetalCommandBuffer() override;

    private:
        friend class MetalQueue;

        /* --- CONSTRUCTORS --- */
        MetalCommandBuffer() = default;

        /* --- PROPERTIES --- */
        const MetalQueue* queue = nullptr;

        id<MTLCommandBuffer> commandBuffer = nil;
        bool recording = false;

        mutable MetalSemaphoreValue completionSemaphoreValue = { }; // Only ever set by the queue it is submitted to (none until first submitted)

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
        constexpr static u32 TIMESTAMP_SAMPLE_BUFFER_SIZE = 256;
        id<MTLCounterSampleBuffer> timestampSampleBuffer = nil;
        u32 timestampSampleCount = 0; // Used within the current recording

        struct RecordedTimestampRegion
        {
            std::string name = { };
            u32 firstSample = 0;
            u32 sampleCount = 0;
            bool complete = true; // Whether every encoder within it was sampled (it is not measured once samples run out)
        };
        std::vector<RecordedTimestampRegion> recordedTimestampRegions = { };
        bool timestampRegionBegan = false;

        // GPU ticks are converted to nanoseconds by comparing how far both clocks advanced from the beginning of a recording to when its samples are read back
        u64 recordingBeginCPUTimestamp = 0;
        u64 recordingBeginGPUTimestamp = 0;
        u64 recordingBeginSemaphoreSignalValue = 0; // Completion value as of beginning, which only changes if the recording was submitted

        std::vector<TimestampRegion> timestampRegions = { }; // Of the last recording to have finished executing

        u32 currentSubpass = 0;
        const MetalRenderPass* currentRenderPass = nullptr;
        const MetalFramebuffer* currentFramebuffer = nullptr;

        const MetalGraphicsPipeline* currentGraphicsPipeline = nullptr;
        const MetalComputePipeline* currentComputePipeline = nullptr;

        u64 initialVertexBufferOffset = 0;
        const MetalBuffer* currentVertexBuffer = nullptr;

        u64 initialIndexBufferOffset = 0;
        const MetalBuffer* currentIndexBuffer = nullptr;

        void UpdateBlitEncoder();
        void BeginSubpassEncoder();

        // Each updates the encoder fence of the device before ending its encoder, so that encoders begun afterwards wait for it (and unbinds the pipeline bound within it, if any)
        void EndRenderEncoder();
        void EndComputeEncoder();
        void EndBlitEncoder();

        // Encoders already wait for all encoded before them, so this only orders work within the current one
        void SynchronizeWithinEncoder(const MTLResource* resource, u64 afterRenderStages, u64 beforeRenderStages);

        // Reserves consecutive samples for an encoder about to be begun, if it is within a timestamp region (returns whether it should sample at all)
        [[nodiscard]] bool ReserveTimestampSamples(u32 sampleCount, u32& outFirstSample);
        void Discard();
        void ReadTimestampRegions();

        [[nodiscard]] bool IsRecording() const override { return recording; }

        [[nodiscard]] const RenderPass* GetCurrentRenderPass() const override { return currentRenderPass; }
        [[nodiscard]] u32 GetCurrentSubpass() const override { return currentSubpass; }
        [[nodiscard]] const GraphicsPipeline* GetCurrentGraphicsPipeline() const override { return currentGraphicsPipeline; }
        [[nodiscard]] const ComputePipeline* GetCurrentComputePipeline() const override { return currentComputePipeline; }
        [[nodiscard]] const Buffer* GetCurrentIndexBuffer() const override { return currentIndexBuffer; }

        [[nodiscard]] bool IsWithinDebugRegion() const override { return debugRegionBegan; }
        [[nodiscard]] bool IsWithinTimestampRegion() const override { return timestampRegionBegan; }
        [[nodiscard]] u32 GetRecordedTimestampRegionCount() const override { return static_cast<u32>(recordedTimestampRegions.size()); }

    };

}
