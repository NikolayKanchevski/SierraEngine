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

    struct VulkanQueueDescription
    {
        u32 family = 0;
        QueueOperations operations = QueueOperations::None;
    };

    struct VulkanSemaphoreValue
    {
        VkSemaphore semaphore = VK_NULL_HANDLE;
        u64 value = 0; // Ignored for binary semaphores
    };

    struct VulkanQueueSubmitInfo
    {
        u32 family = 0;
        std::span<const VulkanSemaphoreValue> semaphoresToWait = { }; // Waited for prior to any work of the submission
        std::span<const VkCommandBuffer> commandBuffers = { };
        std::span<const VkSemaphore> binarySemaphoresToSignal = { }; // Signalled alongside the timeline semaphore of the family
    };

    class SIERRA_API VulkanDevice final : public Device, public VulkanResource
    {
    public:
        /* --- CONSTRUCTORS --- */
        VulkanDevice(const VulkanInstance& instance, VkPhysicalDevice physicalDevice, std::span<const char*> extensions, std::span<const VulkanQueueDescription> queueDescriptions, const void* pNext, const DeviceCreateInfo& createInfo);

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
        [[nodiscard]] std::string_view GetHardwareName() const override { return hardwareName; }

        [[nodiscard]] Version GetBackendVersion() const override { return vulkanVersion; }
        [[nodiscard]] Version GetDriverVersion() const override { return driverVersion; }
        [[nodiscard]] DeviceLimits GetLimits() const override;
        [[nodiscard]] DeviceMemoryUsage GetMemoryUsage() const override;

        [[nodiscard]] bool IsImageFormatSupported(ImageFormat format, ImageUsage usage) const override;
        [[nodiscard]] bool IsImageSamplingSupported(ImageSampling sampling) const override;
        [[nodiscard]] bool IsSamplerAnisotropySupported(SamplerAnisotropy anisotropy) const override;

        [[nodiscard]] const VulkanDeviceFunctionTable& GetFunctionTable() const { return functionTable; }
        [[nodiscard]] bool IsExtensionLoaded(const std::string_view extensionName) const { return std::ranges::contains(loadedExtensions, std::hash<std::string_view>{}(extensionName.data())); }

        [[nodiscard]] VkPhysicalDevice GetVulkanPhysicalDevice() const { return physicalDevice; }
        [[nodiscard]] VkDevice GetVulkanDevice() const { return device; }

        [[nodiscard]] VmaAllocator GetVulkanMemoryAllocator() const { return vmaAllocator; }
        [[nodiscard]] std::span<const std::shared_ptr<VulkanQueueDescription>> GetQueueDescriptions() const { return queueDescriptions; }

        // NOTE: Every queue of a family is the first VkQueue of it, so all submissions (and presentations) to it go through here, where they are externally synchronized (as Vulkan
        // requires), and where each signals the timeline semaphore of the family with a value greater than any before it (output here, as what to wait for to know it has completed)
        [[nodiscard]] VkResult SubmitToQueue(const VulkanQueueSubmitInfo& submitInfo, VulkanSemaphoreValue& outSignalledSemaphoreValue) const;
        [[nodiscard]] VkResult PresentToQueue(u32 family, const VkPresentInfoKHR& presentInfo) const;
        void WaitForQueuesIdle() const;

        [[nodiscard]] VkQueue GetQueue(u32 family) const;
        [[nodiscard]] std::vector<VulkanSemaphoreValue> GetLastQueueSignalledSemaphoreValues() const; // Of the timeline semaphore of every family, as of the last submission to it

        [[nodiscard]] VulkanResourceTable& GetResourceTable() const { return *resourceTable; }
        [[nodiscard]] VkPipelineLayout GetPipelineLayout(const u16 pushConstantMemorySize) const { return pipelineLayouts[pushConstantMemorySize / 4]; }

        [[nodiscard]] VkPhysicalDeviceProperties GetPhysicalDeviceProperties() const;
        VkPhysicalDeviceProperties2 GetPhysicalDeviceProperties2(void* pNext = nullptr) const;

        [[nodiscard]] VkPhysicalDeviceFeatures GetPhysicalDeviceFeatures() const;
        VkPhysicalDeviceFeatures2 GetPhysicalDeviceFeatures2(void* pNext = nullptr) const;

        [[nodiscard]] VkQueueFamilyProperties GetQueueFamilyProperties(u32 family) const;

        /* --- SETTER METHODS --- */
        void SetResourceName(VkHandle64 object, VkObjectType type, std::string_view name) const;
        void SetResourceName(VkHandle32 object, VkObjectType type, std::string_view name) const;

        /* --- OPERATORS --- */
        [[nodiscard]] bool operator==(const VulkanDevice& other) const;
        [[nodiscard]] bool operator!=(const VulkanDevice& other) const;

        /* --- DESTRUCTOR --- */
        ~VulkanDevice() override;

    private:
        const VulkanInstance* instance = nullptr;

        std::string hardwareName;
        Version vulkanVersion = { 1, 0, 0 };
        Version driverVersion = { 1, 0, 0 };

        VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
        VkDevice device = VK_NULL_HANDLE;

        VmaAllocator vmaAllocator = VK_NULL_HANDLE;
        std::vector<std::shared_ptr<VulkanQueueDescription>> queueDescriptions = { };

        VulkanDeviceFunctionTable functionTable = { };
        std::vector<size> loadedExtensions = { };

        struct QueueTimeline
        {
            u32 family = 0;
            VkQueue queue = VK_NULL_HANDLE;

            VkSemaphore semaphore = VK_NULL_HANDLE; // Signalled by every submission to the queue, with values increasing in the order they are submitted in
            u64 lastSignalValue = 0;
            std::mutex mutex = { }; // Guards the queue (which must be externally synchronized) and the last signal value
        };
        std::vector<std::unique_ptr<QueueTimeline>> queueTimelines = { };
        [[nodiscard]] QueueTimeline& GetQueueTimeline(u32 family) const;

        constexpr static u32 PUSH_CONSTANT_ALIGNMENT = 16;
        std::array<VkPipelineLayout, MAX_PUSH_CONSTANT_SIZE / PUSH_CONSTANT_ALIGNMENT + 1> pipelineLayouts = { };

        std::unique_ptr<VulkanResourceTable> resourceTable = nullptr;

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
