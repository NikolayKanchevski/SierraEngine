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

    class SIERRA_API MetalDevice final : public Device, public MetalResource
    {
    public:
        /* --- CONSTRUCTORS --- */
        MetalDevice(const MetalInstance& givenContext, id<MTLDevice> device, const DeviceCreateInfo& createInfo);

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

        [[nodiscard]] Version GetBackendVersion() const override { return context->GetBackendVersion(); }
        [[nodiscard]] Version GetDriverVersion() const override { return driverVersion; }
        [[nodiscard]] DeviceLimits GetLimits() const override;
        [[nodiscard]] DeviceMemoryUsage GetMemoryUsage() const override;

        [[nodiscard]] bool IsImageFormatSupported(ImageFormat format, ImageUsage usage) const override;
        [[nodiscard]] bool IsImageSamplingSupported(ImageSampling sampling) const override;
        [[nodiscard]] bool IsSamplerAnisotropySupported(SamplerAnisotropy anisotropy) const override;

        [[nodiscard]] id<MTLDevice> GetMetalDevice() const { return device; }

        // NOTE: Every queue is the command queue of the device (just as every Vulkan queue of a family is its first one), so command buffers are all committed through here, where each signals
        // the semaphore with a value greater than any before it (returned here, as what to wait for to know it has completed), so that values are signalled in the order of committing
        [[nodiscard]] u64 CommitCommandBuffer(id<MTLCommandBuffer> commandBuffer, u64 semaphoreValueToWait) const;

        [[nodiscard]] id<MTLCommandQueue> GetMetalCommandQueue() const { return commandQueue; }
        [[nodiscard]] id<MTLSharedEvent> GetSemaphore() const { return semaphore; }
        [[nodiscard]] u64 GetLastSemaphoreSignalValue() const; // As of the last commit

        // NOTE: Resources are not tracked by Metal, so every encoder waits on this fence before starting, and updates it once done, which orders all of them in the order of committing (as they all go through the command queue of the device)
        [[nodiscard]] id<MTLFence> GetEncoderFence() const { return encoderFence; }

        [[nodiscard]] MetalResourceTable& GetResourceTable() const { return *resourceTable; } // Bindless argument buffer every encoder binds, which resources write themselves to

        /* --- SETTER METHODS --- */
        void SetResourceName(const MTLResource* resource, std::string_view name) const;

        /* --- OPERATORS --- */
        [[nodiscard]] bool operator==(const MetalDevice& other);
        [[nodiscard]] bool operator!=(const MetalDevice& other);

        /* --- DESTRUCTOR --- */
        ~MetalDevice() override;

    private:
        const MetalInstance* context = nullptr;

        id<MTLDevice> device = nil;
        Version driverVersion = { 1, 0, 0 };

        id<MTLCommandQueue> commandQueue = nil;
        id<MTLSharedEvent> semaphore = nil;
        mutable u64 lastSemaphoreSignalValue = 0;
        id<MTLFence> encoderFence = nil;
        std::unique_ptr<std::mutex> commitMutex = std::make_unique<std::mutex>(); // Guards the last signal value (and is kept behind a pointer so that the device stays movable)

        std::unique_ptr<MetalResourceTable> resourceTable = nullptr;

        // NOTE: These must match the argument buffer layout shaders are translated to Metal with (see SierraEngineEditor/src/Assets/Shaders/Compilers/SlangShaderCompiler.cpp)
        constexpr static u32 RESOURCE_TABLE_UNIFORM_BUFFER_CAPACITY         = 8192;
        constexpr static u32 RESOURCE_TABLE_STORAGE_BUFFER_CAPACITY         = 8192;
        constexpr static u32 RESOURCE_TABLE_SAMPLED_IMAGE_CAPACITY          = 8192;
        constexpr static u32 RESOURCE_TABLE_STORAGE_IMAGE_CAPACITY          = 8192;
        constexpr static u32 RESOURCE_TABLE_SAMPLER_CAPACITY                = 1024;

    };

}
