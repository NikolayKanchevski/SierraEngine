//
// Created by Nikolay Kanchevski on 10.09.23.
//

#pragma once

#include <vk_mem_alloc.h>

#include "../Device.h"
#include "VulkanResource.h"

#include "VulkanInstance.h"
#include "VulkanDeviceFunctionTable.h"
#include "VulkanResourceTable.h"

namespace Sierra
{

    struct VulkanSemaphoreValue
    {
        VkSemaphore semaphore = VK_NULL_HANDLE;
        u64 value = 0; // Ignored for binary semaphores
    };

    struct VulkanQueueSubmitInfo
    {
        u32 queueIndex = 0;
        std::span<const VulkanSemaphoreValue> semaphoresToWait = { }; // Waited for prior to any work of the submission
        std::span<const VkCommandBuffer> commandBuffers = { };
        std::span<const VkSemaphore> binarySemaphoresToSignal = { }; // Signalled alongside the timeline semaphore of the queue
    };

    struct VulkanQueueDescription
    {
        u32 family = 0;
        QueueOperations operations = QueueOperations::None;

        VkQueue queue = VK_NULL_HANDLE;
        VkSemaphore timelineSemaphore = VK_NULL_HANDLE;

        mutable u64 lastSignalValue = 0;
        mutable std::mutex mutex = { };

        mutable u32 referenceCount = 0;
    };

    /* --- CONVERSIONS --- */
    SIERRA_API DeviceResult VkResultToDeviceResult(VkResult result);

    class SIERRA_API VulkanDevice final : public Device, public VulkanResource
    {
    public:
        /* --- CONSTANTS --- */
        constexpr static u32 PUSH_CONSTANT_ALIGNMENT = 16;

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
        [[nodiscard]] std::string_view GetHardwareName() const override;
        [[nodiscard]] Version GetBackendVersion() const override;
        [[nodiscard]] Version GetDriverVersion() const override;
        [[nodiscard]] DeviceLimits GetLimits() const override;
        [[nodiscard]] DeviceFeatures GetEnabledFeatures() const override { return enabledFeatures; }
        [[nodiscard]] DeviceMemoryUsage GetMemoryUsage() const override;

        [[nodiscard]] bool IsImageFormatSupported(ImageFormat format, ImageUsage usage) const override;

        [[nodiscard]] const VulkanDeviceDescription& GetDescription() const { return instance->GetDeviceDescriptions()[descriptionIndex]; }
        [[nodiscard]] bool IsExtensionLoaded(std::string_view extensionName) const;

        [[nodiscard]] VkPhysicalDevice GetVulkanPhysicalDevice() const { return GetDescription().physicalDevice; }
        [[nodiscard]] VkDevice GetVulkanDevice() const { return device; }
        [[nodiscard]] const VulkanDeviceFunctionTable& GetFunctionTable() const { return functionTable; }
        [[nodiscard]] VmaAllocator GetVulkanMemoryAllocator() const { return vmaAllocator; }
        [[nodiscard]] std::span<const VulkanQueueDescription> GetQueueDescriptions() const { return queueDescriptions; }

        // NOTE: A VkQueue can be shared by any number of queues (and swapchains), so all submissions (and presentations) to it go through here, where they are externally synchronized (as Vulkan
        // requires), and where each signals the timeline semaphore of the VkQueue with a value greater than any before it (output here, as what to wait for to know it has completed)
        [[nodiscard]] VkResult SubmitToQueue(const VulkanQueueSubmitInfo& submitInfo, VulkanSemaphoreValue& outSignalledSemaphoreValue) const;
        [[nodiscard]] VkResult PresentToQueue(u32 queueIndex, const VkPresentInfoKHR& presentInfo) const;
        void WaitForQueuesIdle() const;

        [[nodiscard]] std::vector<VulkanSemaphoreValue> GetLastQueueSignalledSemaphoreValues() const; // Of the timeline semaphore of every VkQueue, as of the last submission to it

        [[nodiscard]] VulkanResourceTable& GetResourceTable() const { return resourceTable; }
        [[nodiscard]] VkPipelineLayout GetPipelineLayout(const u16 pushConstantMemorySize) const { return pipelineLayouts[pushConstantMemorySize / 4]; }

        /* --- SETTER METHODS --- */
        bool SetResourceName(VkPointerHandle resource, VkObjectType type, std::string_view name) const;
        bool SetResourceName(VkNumericHandle resource, VkObjectType type, std::string_view name) const;

        /* --- DESTRUCTOR --- */
        ~VulkanDevice() override;

    private:
        friend class VulkanInstance;
        friend class VulkanQueue;

        /* --- CONSTRUCTORS --- */
        VulkanDevice() = default;

        /* --- PROPERTIES --- */
        u32 descriptionIndex = 0;
        const VulkanInstance* instance = nullptr;

        VkDevice device = VK_NULL_HANDLE;
        VulkanDeviceFunctionTable functionTable = { };
        VmaAllocator vmaAllocator = VK_NULL_HANDLE;

        DeviceFeatures enabledFeatures = DeviceFeatures::None;
        std::vector<const char*> extensions = { };

        std::vector<VulkanQueueDescription> queueDescriptions = { };
        mutable VulkanResourceTable resourceTable = { };

        std::array<VkPipelineLayout, DeviceLimits::maxPushConstantSize / PUSH_CONSTANT_ALIGNMENT + 1> pipelineLayouts = { };


        template<typename T>
        struct DestructionQueueEntry
        {
            u64 waitValue = 0;
            std::unique_ptr<T> resource = nullptr;
        };

        std::deque<DestructionQueueEntry<Buffer>> bufferQueue = { };
        std::deque<DestructionQueueEntry<Image>> imageQueue = { };

    };

}
