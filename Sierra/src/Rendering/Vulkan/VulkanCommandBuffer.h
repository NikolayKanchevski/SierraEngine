//
// Created by Nikolay Kanchevski on 11.12.23.
//

#pragma once

#include "../CommandBuffer.h"
#include "VulkanResource.h"

#include "VulkanDevice.h"
#include "VulkanQueue.h"
#include "VulkanGraphicsPipeline.h"
#include "VulkanComputePipeline.h"
#include "VulkanRenderPass.h"
#include "VulkanFramebuffer.h"
#include "VulkanResourceTable.h"
#include "VulkanBuffer.h"
#include "VulkanImage.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */
    [[nodiscard]] CommandResult VkResultToCommandResult(VkResult result);
    [[nodiscard]] SIERRA_API VkAccessFlags BufferCommandUsageToVkAccessFlags(BufferCommandUsage bufferCommandUsage);
    [[nodiscard]] SIERRA_API VkPipelineStageFlags BufferCommandUsageToVkPipelineStageFlags(BufferCommandUsage bufferCommandUsage);
    [[nodiscard]] SIERRA_API VkImageLayout ImageCommandUsageToVkLayout(ImageCommandUsage imageCommandUsage);
    [[nodiscard]] SIERRA_API VkAccessFlags ImageCommandUsageToVkAccessFlags(ImageCommandUsage imageCommandUsage);
    [[nodiscard]] SIERRA_API VkPipelineStageFlags ImageCommandUsageToVkPipelineStageFlags(ImageCommandUsage imageCommandUsage);

    class SIERRA_API VulkanCommandBuffer final : public CommandBuffer, public VulkanResource
    {
    public:
        /* --- POLLING METHODS --- */
        [[nodiscard]] CommandResult Begin() override;
        [[nodiscard]] CommandResult End() override;

        CommandResult SynchronizeBufferUsage(const Buffer& buffer, const BufferSynchronizeInfo& synchronizeInfo) override;
        CommandResult SynchronizeImageUsage(const Image& image, const ImageSynchronizeInfo& synchronizeInfo) override;

        CommandResult CopyBufferToBuffer(const Buffer& sourceBuffer, const Buffer& destinationBuffer, const BufferToBufferCopyInfo& copyInfo) override;
        CommandResult CopyBufferToImage(const Buffer& buffer, const Image& image, const BufferToImageCopyInfo& copyInfo) override;
        CommandResult CopyImageToBuffer(const Image& image, const Buffer& buffer, const ImageToBufferCopyInfo& copyInfo) override;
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

        [[nodiscard]] VkCommandBuffer GetVulkanCommandBuffer() const { return commandBuffer; }
        [[nodiscard]] u32 GetQueueFamily() const { return queue->GetFamily(); }

        [[nodiscard]] QueueOperations GetOperations() const { return operations; }
        [[nodiscard]] const VulkanSemaphoreValue& GetCompletionSemaphoreValue() const { return completionSemaphoreValue; } // Signalled once its last submission completes (none until first submitted)
        [[nodiscard]] std::span<const VulkanSemaphoreValue> GetAcquisitionSemaphoreValues() const { return acquisitionSemaphoreValues; } // Of swapchain images used within it

        /* --- DESTRUCTOR --- */
        ~VulkanCommandBuffer() override;

    private:
        friend class VulkanQueue;

        /* --- CONSTRUCTORS --- */
        VulkanCommandBuffer() = default;

        /* --- PROPERTIES --- */
        const VulkanQueue* queue = nullptr;

        VkCommandPool commandPool = VK_NULL_HANDLE;
        VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
        bool recording = false;

        QueueOperations operations = QueueOperations::None;
        mutable VulkanSemaphoreValue completionSemaphoreValue = { }; // Only ever set by the queue it is submitted to
        std::vector<VulkanSemaphoreValue> acquisitionSemaphoreValues = { };

        bool debugRegionBegan = false;

        VkQueryPool timestampQueryPool = VK_NULL_HANDLE; // Only created if the queue supports timestamps
        f64 timestampPeriod = 0.0; // Nanoseconds per tick
        u64 timestampMask = 0; // Bits of a timestamp which are valid

        bool timestampRegionBegan = false;
        bool timestampRegionStarted = false; // Whether the start of the current region has been written, which happens right before the first pass within it
        std::vector<std::string> timestampRegionNames = { }; // Of every region begun within the current recording, the [i]-th one using queries [2i] and [2i + 1]
        std::vector<TimestampRegion> timestampRegions = { };

        u32 currentSubpass = 0;
        const VulkanRenderPass* currentRenderPass = nullptr;
        const VulkanFramebuffer* currentFramebuffer = nullptr;
        std::variant<std::monostate, const VulkanGraphicsPipeline*, const VulkanComputePipeline*> currentPipeline = std::monostate { };

        const VulkanBuffer* currentVertexBuffer = nullptr;
        const VulkanBuffer* currentIndexBuffer = nullptr;

        void WriteTimestampRegionStart();
        void UnbindComputePipeline();
        [[nodiscard]] VkResult ReadTimestampRegions();
        void Discard();
        void WaitForImageAcquisition(const VulkanImage& image);

        [[nodiscard]] bool IsRecording() const override { return recording; }

        [[nodiscard]] const RenderPass* GetCurrentRenderPass() const override { return currentRenderPass; }
        [[nodiscard]] u32 GetCurrentSubpass() const override { return currentSubpass; }
        [[nodiscard]] const GraphicsPipeline* GetCurrentGraphicsPipeline() const override { return std::holds_alternative<const VulkanGraphicsPipeline*>(currentPipeline) ? std::get<const VulkanGraphicsPipeline*>(currentPipeline) : nullptr; }
        [[nodiscard]] const ComputePipeline* GetCurrentComputePipeline() const override { return std::holds_alternative<const VulkanComputePipeline*>(currentPipeline) ? std::get<const VulkanComputePipeline*>(currentPipeline) : nullptr; }
        [[nodiscard]] const Buffer* GetCurrentIndexBuffer() const override { return currentIndexBuffer; }

        [[nodiscard]] bool IsWithinDebugRegion() const override { return debugRegionBegan; }
        [[nodiscard]] bool IsWithinTimestampRegion() const override { return timestampRegionBegan; }
        [[nodiscard]] u32 GetRecordedTimestampRegionCount() const override { return static_cast<u32>(timestampRegionNames.size()); }

    };

}
