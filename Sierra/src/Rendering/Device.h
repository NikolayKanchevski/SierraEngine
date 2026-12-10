//
// Created by Nikolay Kanchevski on 21.11.23.
//

#pragma once

#include "RenderingResource.h"

#include "Image.h"
#include "Queue.h"
#include "Buffer.h"
#include "Shader.h"
#include "Sampler.h"
#include "Swapchain.h"
#include "RenderPass.h"
#include "Framebuffer.h"
#include "ComputePipeline.h"
#include "../Core/Version.h"
#include "GraphicsPipeline.h"
#include "DestructionScheduler.h"

namespace Sierra
{

    struct DeviceLimits
    {
        u64 maxUniformBufferMemorySize = 0;
        u32 uniformBufferCapacity = 0;

        u64 maxStorageBufferMemorySize = 0;
        u32 storageBufferCapacity = 0;

        u32 maxLineImageDimensions = 0;
        u32 maxPlaneImageDimensions = 0;
        u32 maxVolumeImageDimensions = 0;
        u32 maxCubeImageDimensions = 0;
        u32 sampledImageCapacity = 0;
        u32 storageImageCapacity = 0;
        u32 samplerCapacity = 0;

        u32 maxFramebufferWidth = 0;
        u32 maxFramebufferHeight = 0;
        u32x3 maxWorkGroupSize = { 0, 0, 0 };
        ImageSampling highestImageSampling = ImageSampling::x1;
        SamplerAnisotropy highestSamplerAnisotropy = SamplerAnisotropy::x1;
    };

    struct DeviceMemoryUsage
    {
        u64 usedMemorySize = 0;
        u64 budgetMemorySize = 0;
    };

    struct DeviceRequirements
    {
        DeviceLimits limits = { };
    };

    struct DeviceCreateInfo
    {
        std::string_view name = "Device";
        DeviceRequirements requirements = { };
    };

    class SIERRA_API Device : public virtual RenderingResource
    {
    public:
        /* --- POLLING METHODS --- */
        virtual DeviceResult CreateBuffer(const BufferCreateInfo& createInfo, std::unique_ptr<Buffer>& outBuffer) const = 0;
        virtual DeviceResult CreateImage(const ImageCreateInfo& createInfo, std::unique_ptr<Image>& outImage) const = 0;
        virtual DeviceResult CreateSampler(const SamplerCreateInfo& createInfo, std::unique_ptr<Sampler>& outSampler) const = 0;

        virtual DeviceResult CreateRenderPass(const RenderPassCreateInfo& createInfo, std::unique_ptr<RenderPass>& outRenderPass) const = 0;
        virtual DeviceResult CreateFramebuffer(const FramebufferCreateInfo& createInfo, std::unique_ptr<Framebuffer>& outFramebuffer) const = 0;
        virtual DeviceResult CreateSwapchain(const SwapchainCreateInfo& createInfo, std::unique_ptr<Swapchain>& outSwapchain) const = 0;

        virtual DeviceResult CreateShader(const ShaderCreateInfo& createInfo, std::unique_ptr<Shader>& outShader) const = 0;
        virtual DeviceResult CreateGraphicsPipeline(const GraphicsPipelineCreateInfo& createInfo, std::unique_ptr<GraphicsPipeline>& outGraphicsPipeline) const = 0;
        virtual DeviceResult CreateComputePipeline(const ComputePipelineCreateInfo& createInfo, std::unique_ptr<ComputePipeline>& outComputePipeline) const = 0;

        virtual DeviceResult CreateQueue(const QueueCreateInfo& createInfo, std::unique_ptr<Queue>& outQueue) const = 0;
        virtual DeviceResult CreateDestructionScheduler(const DestructionSchedulerCreateInfo& createInfo, std::unique_ptr<DestructionScheduler>& outDestructionScheduler) const = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual std::string_view GetHardwareName() const = 0;
        [[nodiscard]] virtual Version GetBackendVersion() const = 0;
        [[nodiscard]] virtual Version GetDriverVersion() const = 0;
        [[nodiscard]] virtual DeviceLimits GetLimits() const = 0;
        [[nodiscard]] virtual DeviceMemoryUsage GetMemoryUsage() const = 0;

        [[nodiscard]] virtual bool IsImageFormatSupported(ImageFormat format, ImageUsage usage) const = 0;
        [[nodiscard]] std::optional<ImageFormat> GetSupportedImageFormat(ImageFormat preferredFormat, ImageUsage usage) const;

        [[nodiscard]] virtual bool IsImageSamplingSupported(ImageSampling sampling) const = 0;
        [[nodiscard]] ImageSampling GetHighestImageSamplingSupported() const;

        [[nodiscard]] virtual bool IsSamplerAnisotropySupported(SamplerAnisotropy anisotropy) const = 0;
        [[nodiscard]] SamplerAnisotropy GetHighestSamplerAnisotropySupported() const;

        /* --- CONSTANTS --- */
        constexpr static u8 MAX_PUSH_CONSTANT_SIZE = 128;

    protected:
        /* --- CONSTRUCTORS --- */
        explicit Device(const DeviceCreateInfo& createInfo);

    };

}
