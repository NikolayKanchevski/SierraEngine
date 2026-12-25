//
// Created by Nikolay Kanchevski on 27.01.24.
//

#pragma once

#include "../Sampler.h"
#include "VulkanResource.h"

#include "VulkanDevice.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API VkFilter SamplerSampleModeToVkFilter(SamplerFilter sampleMode);
    [[nodiscard]] SIERRA_API VkSamplerMipmapMode SamplerSampleModeToVkSamplerMipMapMode(SamplerFilter sampleMode);
    [[nodiscard]] SIERRA_API VkSamplerAddressMode SamplerExtendModeToVkSamplerAddressMode(SamplerAddressMode extendMode);
    [[nodiscard]] SIERRA_API f32 SamplerAnisotropyToFloat32(SamplerAnisotropy anisotropy);
    [[nodiscard]] SIERRA_API VkCompareOp SamplerCompareOperationToVkCompareOp(SamplerCompareOperation compareOperation);
    [[nodiscard]] SIERRA_API VkBorderColor SamplerBorderColorToVkBorderColor(SamplerBorderColor borderColor);

    class SIERRA_API VulkanSampler final : public Sampler, public VulkanResource
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] VkSampler GetVulkanSampler() const { return sampler; }

        /* --- OPERATORS --- */
        [[nodiscard]] operator ShaderSampler() const override { return ShaderSampler(std::to_underlying(resourceID)); }

        /* --- DESTRUCTOR --- */
        ~VulkanSampler() override;

    private:
        friend class VulkanDevice;

        /* --- CONSTRUCTORS --- */
        VulkanSampler() = default;

        /* --- PROPERTIES --- */
        const VulkanDevice* device = nullptr;

        VkSampler sampler = VK_NULL_HANDLE;
        SamplerID resourceID = { };

    };

}
