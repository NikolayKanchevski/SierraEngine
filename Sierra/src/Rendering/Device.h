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

    enum class DeviceType : u8
    {
        Unknown,
        Integrated,
        Discrete,
        Virtual,
        CPU
    };

    struct DeviceLimits
    {
        constexpr static u16 maxUniformBufferMemorySize = 16'000;
        u32 uniformBufferCapacity = 0;

        u64 maxStorageBufferMemorySize = 0;
        u32 storageBufferCapacity = 0;

        u32 maxLineImageDimensions = 0;
        u32 maxPlaneImageDimensions = 0;
        u32 maxVolumeImageDimensions = 0;
        u32 maxCubeImageDimensions = 0;

        constexpr static u8 maxPushConstantSize = 128;

        u32 sampledImageCapacity = 0;
        u32 storageImageCapacity = 0;
        u32 samplerCapacity = 0;

        u32 maxFramebufferWidth = 0;
        u32 maxFramebufferHeight = 0;


        u32 maxDrawIndirectCount = 0;
        u32x3 maxWorkGroupSize = { 0, 0, 0 }; // Threads within a single work group
        u32x3 maxWorkGroupCount = { 0, 0, 0 }; // Work groups within a single dispatch

        ImageSampling highestImageSampling = ImageSampling::x1;
        SamplerAnisotropy highestSamplerAnisotropy = SamplerAnisotropy::x1;
    };

    struct DeviceMemoryUsage
    {
        u64 usedMemorySize = 0;
        u64 budgetMemorySize = 0;
    };

    enum class DeviceFeatures : u16
    {
        None                = 0x0000,
        TimestampQueries    = 0x0001,
        WireframeShading    = 0x0002
    };
    SR_DEFINE_ENUM_FLAG_OPERATORS(DeviceFeatures);

    struct DeviceRequirements
    {
        DeviceLimits limits = { };
        QueueOperations operations = QueueOperations::All;
        DeviceFeatures features = DeviceFeatures::None;
    };

    enum class DeviceSharing : bool
    {
        Exclusive,
        Shared
    };

    struct DeviceCreateInfo
    {
        std::string_view name = "Device";
        DeviceRequirements requirements = { };

        DeviceType preferredType = DeviceType::Discrete;
        DeviceSharing preferredSharing = DeviceSharing::Exclusive;
        DeviceFeatures optionalFeatures = DeviceFeatures::None;
    };

    enum class [[nodiscard]] DeviceResult : u8
    {
        Unknown,
        Success,
        InvalidCreateInfo,
        LimitExceeded,
        InsufficientRAM,
        InsufficientVRAM,
        UnsupportedFeature,
        UnsupportedFormat
    };

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API std::string_view DeviceResultToString(DeviceResult result);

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

        [[nodiscard]] virtual DeviceFeatures GetEnabledFeatures() const = 0;
        [[nodiscard]] bool IsFeatureEnabled(DeviceFeatures features) const;

        [[nodiscard]] virtual bool IsImageFormatSupported(ImageFormat format, ImageUsage usage) const = 0;
        [[nodiscard]] std::optional<ImageFormat> GetSupportedImageFormat(ImageFormat preferredFormat, ImageUsage usage) const;

        [[nodiscard]] bool IsImageSamplingSupported(ImageSampling sampling) const;
        [[nodiscard]] ImageSampling GetHighestImageSamplingSupported() const;

        [[nodiscard]] bool IsSamplerAnisotropySupported(SamplerAnisotropy anisotropy) const;
        [[nodiscard]] SamplerAnisotropy GetHighestSamplerAnisotropySupported() const;

    protected:
        /* --- CONSTRUCTORS --- */
        Device() = default;

    };

}
