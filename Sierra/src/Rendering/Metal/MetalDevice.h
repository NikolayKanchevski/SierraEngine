//
// Created by Nikolay Kanchevski on 21.11.23.
//

#pragma once

#if !defined(__OBJC__)
    namespace Sierra
    {
        using MTLDevice = void;
        using MTLCommandQueue = void;

        using MTLSharedEvent = void;
        using MTLCommandBuffer = void;
        using MTLFence = void;
    }
#endif

#include "../Device.h"
#include "MetalResource.h"

#include "MetalInstance.h"
#include "MetalResourceTable.h"

namespace Sierra
{

    struct MetalSemaphoreValue
    {
        id<MTLSharedEvent> semaphore = nil;
        u64 value = 0;
    };

    struct MetalQueueSubmitInfo
    {
        u32 queueIndex = 0;
        std::span<const MetalSemaphoreValue> semaphoresToWait = { }; // Waited for prior to any work of the submission
        id<MTLCommandBuffer> commandBuffer = nil;
    };

    struct MetalQueueDescription
    {
        QueueOperations operations = QueueOperations::All;

        id<MTLCommandQueue> commandQueue = nil;
        id<MTLSharedEvent> semaphore = nil;

        // NOTE: Resources are not tracked by Metal, so every encoder of the queue waits on this fence before starting, and updates it once done, which orders all of them in the order of committing (a fence cannot order encoders of different command queues, which are instead ordered by waiting on semaphores)
        id<MTLFence> encoderFence = nil;

        mutable u64 lastSignalValue = 0;
        mutable std::mutex mutex = { };

        mutable u32 referenceCount = 0;
    };

    class SIERRA_API MetalDevice final : public Device, public MetalResource
    {
    public:
        /* --- POLLING METHODS --- */
        DeviceResult CreateBuffer(const BufferCreateInfo& createInfo, std::unique_ptr<Buffer>& outBuffer) const override;
        DeviceResult CreateImage(const ImageCreateInfo& createInfo, std::unique_ptr<Image>& outImage) const override;
        DeviceResult CreateSampler(const SamplerCreateInfo& createInfo, std::unique_ptr<Sampler>& outSampler) const override;

        DeviceResult CreateRenderPass(const RenderPassCreateInfo& createInfo, std::unique_ptr<RenderPass>& outRenderPass) const override;
        DeviceResult CreateFramebuffer(const FramebufferCreateInfo& createInfo, std::unique_ptr<Framebuffer>& outFramebuffer) const override;
        DeviceResult CreateSwapchain(const SwapchainCreateInfo& createInfo, std::unique_ptr<Swapchain>& outSwapchain) const override;

        DeviceResult CreateShader(const ShaderCreateInfo& createInfo, std::unique_ptr<Shader>& outShader) const override;
        DeviceResult CreateGraphicsPipeline(const GraphicsPipelineCreateInfo& createInfo, std::unique_ptr<GraphicsPipeline>& outGraphicsPipeline) const override;
        DeviceResult CreateComputePipeline(const ComputePipelineCreateInfo& createInfo, std::unique_ptr<ComputePipeline>& outComputePipeline) const override;

        DeviceResult CreateQueue(const QueueCreateInfo& createInfo, std::unique_ptr<Queue>& outQueue) const override;
        DeviceResult CreateDestructionScheduler(const DestructionSchedulerCreateInfo& createInfo, std::unique_ptr<DestructionScheduler>& outDestructionScheduler) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::string_view GetHardwareName() const override { return GetDescription().name; }
        [[nodiscard]] Version GetBackendVersion() const override { return instance->GetBackendVersion(); }
        [[nodiscard]] Version GetDriverVersion() const override { return GetDescription().driverVersion; }
        [[nodiscard]] DeviceLimits GetLimits() const override { return GetDescription().limits; }
        [[nodiscard]] DeviceFeatures GetEnabledFeatures() const override { return enabledFeatures; }
        [[nodiscard]] DeviceMemoryUsage GetMemoryUsage() const override;

        [[nodiscard]] bool IsImageFormatSupported(ImageFormat format, ImageUsage usage) const override;

        [[nodiscard]] const MetalDeviceDescription& GetDescription() const { return instance->GetDeviceDescriptions()[descriptionIndex]; }
        [[nodiscard]] id<MTLDevice> GetMetalDevice() const { return GetDescription().device; }
        [[nodiscard]] std::span<const MetalQueueDescription> GetQueueDescriptions() const { return queueDescriptions; }

        // NOTE: Every submission goes through here, where each signals the semaphore of its queue with a value greater than any before it (output here, as what to wait for to know it has completed), so that values are signalled in the order of committing
        [[nodiscard]] bool SubmitToQueue(const MetalQueueSubmitInfo& submitInfo, MetalSemaphoreValue& outSignalledSemaphoreValue) const;
        [[nodiscard]] std::vector<MetalSemaphoreValue> GetLastQueueSignalledSemaphoreValues() const; // Of the semaphore of every queue, as of the last submission to it

        [[nodiscard]] MetalResourceTable& GetResourceTable() const { return resourceTable; } // Bindless argument buffer every encoder binds, which resources write themselves to

        /* --- SETTER METHODS --- */
        void SetResourceName(const MTLResource* resource, std::string_view name) const;

        /* --- OPERATORS --- */
        [[nodiscard]] bool operator==(const MetalDevice& other) const { return instance == other.instance && descriptionIndex == other.descriptionIndex; }
        [[nodiscard]] bool operator!=(const MetalDevice& other) const { return !(*this == other); }

        /* --- CONSTANTS --- */
        constexpr static u32 QUEUE_COUNT = 4; // Metal has no limit, but a fixed pool keeps queues from being created freely (and matches what Vulkan exposes on Apple GPUs)

        /* --- DESTRUCTOR --- */
        ~MetalDevice() override;

    private:
        friend class MetalInstance;
        friend class MetalQueue;

        /* --- CONSTRUCTORS --- */
        MetalDevice() = default;

        /* --- PROPERTIES --- */
        u32 descriptionIndex = 0;
        const MetalInstance* instance = nullptr;

        DeviceFeatures enabledFeatures = DeviceFeatures::None;

        std::vector<MetalQueueDescription> queueDescriptions = { };
        mutable MetalResourceTable resourceTable = { };

    };

}
