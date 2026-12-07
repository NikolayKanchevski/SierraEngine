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
    [[nodiscard]] SIERRA_API VkAccessFlags BufferCommandUsageToVkAccessFlags(BufferCommandUsage bufferCommandUsage) noexcept;
    [[nodiscard]] SIERRA_API VkPipelineStageFlags BufferCommandUsageToVkPipelineStageFlags(BufferCommandUsage bufferCommandUsage) noexcept;
    [[nodiscard]] SIERRA_API VkImageLayout ImageCommandUsageToVkLayout(ImageCommandUsage imageCommandUsage) noexcept;
    [[nodiscard]] SIERRA_API VkAccessFlags ImageCommandUsageToVkAccessFlags(ImageCommandUsage imageCommandUsage) noexcept;
    [[nodiscard]] SIERRA_API VkPipelineStageFlags ImageCommandUsageToVkPipelineStageFlags(ImageCommandUsage imageCommandUsage) noexcept;

    class SIERRA_API VulkanCommandBuffer final : public CommandBuffer, public VulkanResource
    {
    public:
        /* --- CONSTRUCTORS --- */
        VulkanCommandBuffer(const VulkanQueue& queue, const CommandBufferCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        CommandResult Begin() override;
        CommandResult End() override;

        CommandResult SynchronizeBufferUsage(const Buffer& buffer, const BufferSynchronizeInfo& synchronizeInfo) override;
        CommandResult SynchronizeImageUsage(const Image& image, const ImageSynchronizeInfo& synchronizeInfo) override;

        CommandResult CopyBufferToBuffer(const Buffer& sourceBuffer, const Buffer& destinationBuffer, const BufferToBufferCopyInfo& copyInfo) override;
        CommandResult CopyBufferToImage(const Buffer& buffer, const Image& image, const BufferToImageCopyInfo& copyInfo) override;
        CommandResult CopyImageToBuffer(const Image& image, const Buffer& buffer, const ImageToBufferCopyInfo& copyInfo) override;
        CommandResult GenerateMipMapsForImage(const Image& image) override;

        CommandResult PushConstants(std::span<const uint8> buffer) override;

        CommandResult BeginRenderPass(const RenderPass& renderPass, const Framebuffer& framebuffer) override;
        CommandResult BeginNextSubpass() override;
        CommandResult EndRenderPass() override;

        CommandResult SetScissor(Vector4UInt scissor) override;

        CommandResult BindVertexBuffer(const Buffer& vertexBuffer, uint64 offset) override;
        CommandResult BindIndexBuffer(const Buffer& indexBuffer, uint64 offset) override;

        CommandResult BindPipeline(const GraphicsPipeline& graphicsPipeline) override;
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

        [[nodiscard]] VkCommandBuffer GetVulkanCommandBuffer() const noexcept { return commandBuffer; }
        [[nodiscard]] uint32 GetQueueFamily() const noexcept { return queue->GetFamily(); }

        [[nodiscard]] QueueOperations GetOperations() const noexcept { return operations; }
        [[nodiscard]] const VulkanSemaphoreValue& GetCompletionSemaphoreValue() const noexcept { return completionSemaphoreValue; } // Signalled once its last submission completes (none until first submitted)
        [[nodiscard]] std::span<const VulkanSemaphoreValue> GetAcquisitionSemaphoreValues() const noexcept { return acquisitionSemaphoreValues; } // Of swapchain images used within it

        /* --- DESTRUCTOR --- */
        ~VulkanCommandBuffer() noexcept override;

    private:
        const VulkanQueue* queue = nullptr;

        VkCommandPool commandPool = VK_NULL_HANDLE;
        VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
        bool recording = false;

        QueueOperations operations = QueueOperations::None;
        friend class VulkanQueue;
        mutable VulkanSemaphoreValue completionSemaphoreValue = { }; // Only ever set by the queue it is submitted to
        std::vector<VulkanSemaphoreValue> acquisitionSemaphoreValues = { };

        bool debugRegionBegan = false;

        VkQueryPool timestampQueryPool = VK_NULL_HANDLE; // Only created if the queue supports timestamps
        float64 timestampPeriod = 0.0; // Nanoseconds per tick
        uint64 timestampMask = 0; // Bits of a timestamp which are valid

        bool timestampRegionBegan = false;
        bool timestampRegionStarted = false; // Whether the start of the current region has been written, which happens right before the first pass within it
        std::vector<std::string> timestampRegionNames = { }; // Of every region begun within the current recording, the [i]-th one using queries [2i] and [2i + 1]
        std::vector<TimestampRegion> timestampRegions = { };

        uint32 currentSubpass = 0;
        const VulkanRenderPass* currentRenderPass = nullptr;
        const VulkanFramebuffer* currentFramebuffer = nullptr;
        std::variant<std::monostate, const VulkanGraphicsPipeline*, const VulkanComputePipeline*> currentPipeline = std::monostate { };

        const VulkanBuffer* currentVertexBuffer = nullptr;
        const VulkanBuffer* currentIndexBuffer = nullptr;

        void WriteTimestampRegionStart();
        void UnbindComputePipeline();
        void ReadTimestampRegions();
        void WaitForImageAcquisition(const VulkanImage& image);

        [[nodiscard]] bool IsRecording() const noexcept override { return recording; }

        [[nodiscard]] const RenderPass* GetCurrentRenderPass() const noexcept override { return currentRenderPass; }
        [[nodiscard]] uint32 GetCurrentSubpass() const noexcept override { return currentSubpass; }
        [[nodiscard]] const GraphicsPipeline* GetCurrentGraphicsPipeline() const noexcept override { return std::holds_alternative<const VulkanGraphicsPipeline*>(currentPipeline) ? std::get<const VulkanGraphicsPipeline*>(currentPipeline) : nullptr; }
        [[nodiscard]] const ComputePipeline* GetCurrentComputePipeline() const noexcept override { return std::holds_alternative<const VulkanComputePipeline*>(currentPipeline) ? std::get<const VulkanComputePipeline*>(currentPipeline) : nullptr; }
        [[nodiscard]] const Buffer* GetCurrentIndexBuffer() const noexcept override { return currentIndexBuffer; }

        [[nodiscard]] bool IsWithinDebugRegion() const noexcept override { return debugRegionBegan; }
        [[nodiscard]] bool IsWithinTimestampRegion() const noexcept override { return timestampRegionBegan; }
        [[nodiscard]] uint32 GetRecordedTimestampRegionCount() const noexcept override { return static_cast<uint32>(timestampRegionNames.size()); }

    };

}
