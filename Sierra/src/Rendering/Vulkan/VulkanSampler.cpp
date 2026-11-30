//
// Created by Nikolay Kanchevski on 27.01.24.
//

#include "VulkanSampler.h"

#include "VulkanErrorHandler.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    VkFilter SamplerSampleModeToVkFilter(const SamplerFilter sampleMode) noexcept
    {
        switch (sampleMode)
        {
            case SamplerFilter::Nearest:   return VK_FILTER_NEAREST;
            case SamplerFilter::Linear:    return VK_FILTER_LINEAR;
        }

        return VK_FILTER_NEAREST;
    }

    VkSamplerMipmapMode SamplerSampleModeToVkSamplerMipMapMode(const SamplerFilter sampleMode) noexcept
    {
        switch (sampleMode)
        {
            case SamplerFilter::Nearest:    return VK_SAMPLER_MIPMAP_MODE_NEAREST;
            case SamplerFilter::Linear:     return VK_SAMPLER_MIPMAP_MODE_LINEAR;
        }

        return VK_SAMPLER_MIPMAP_MODE_NEAREST;
    }

    VkSamplerAddressMode SamplerExtendModeToVkSamplerAddressMode(const SamplerAddressMode extendMode) noexcept
    {
        switch (extendMode)
        {
            case SamplerAddressMode::Repeat:             return VK_SAMPLER_ADDRESS_MODE_REPEAT;
            case SamplerAddressMode::MirroredRepeat:     return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
            case SamplerAddressMode::ClampToEdge:        return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
            case SamplerAddressMode::ClampToBorder:      return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
        }

        return VK_SAMPLER_ADDRESS_MODE_REPEAT;
    }

    float32 SamplerAnisotropyToFloat32(const SamplerAnisotropy anisotropy) noexcept
    {
        switch (anisotropy)
        {
            case SamplerAnisotropy::x1:     return 1.0f;
            case SamplerAnisotropy::x2:     return 2.0f;
            case SamplerAnisotropy::x4:     return 4.0f;
            case SamplerAnisotropy::x8:     return 8.0f;
            case SamplerAnisotropy::x16:    return 16.0f;
            case SamplerAnisotropy::x32:    return 32.0f;
            case SamplerAnisotropy::x64:    return 64.0f;
        }

        return 1.0f;
    }

    VkCompareOp SamplerCompareOperationToVkCompareOp(const SamplerCompareOperation compareOperation) noexcept
    {
        switch (compareOperation)
        {
            case SamplerCompareOperation::None:             return VK_COMPARE_OP_ALWAYS;
            case SamplerCompareOperation::Equal:            return VK_COMPARE_OP_EQUAL;
            case SamplerCompareOperation::NotEqual:         return VK_COMPARE_OP_NOT_EQUAL;
            case SamplerCompareOperation::Less:             return VK_COMPARE_OP_LESS;
            case SamplerCompareOperation::Greater:          return VK_COMPARE_OP_GREATER;
            case SamplerCompareOperation::LessOrEqual:      return VK_COMPARE_OP_LESS_OR_EQUAL;
            case SamplerCompareOperation::GreaterOrEqual:   return VK_COMPARE_OP_GREATER_OR_EQUAL;
        }

        return VK_COMPARE_OP_ALWAYS;
    }

    VkBorderColor SamplerBorderColorToVkBorderColor(const SamplerBorderColor borderColor) noexcept
    {
        switch (borderColor)
        {
            case SamplerBorderColor::Transparent:   return VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
            case SamplerBorderColor::White:         return VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
            case SamplerBorderColor::Black:         return VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK;
        }

        return VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
    }

    /* --- CONSTRUCTORS --- */

    VulkanSampler::VulkanSampler(const VulkanDevice& givenDevice, const SamplerCreateInfo& createInfo)
        : VulkanResource(createInfo.name), Sampler(createInfo), device(&givenDevice)
    {
        // Set up sampler create info
        const VkSamplerCreateInfo samplerCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
            .magFilter = SamplerSampleModeToVkFilter(createInfo.magFilter),
            .minFilter = SamplerSampleModeToVkFilter(createInfo.minFilter),
            .mipmapMode = SamplerSampleModeToVkSamplerMipMapMode(createInfo.minFilter),
            .addressModeU = SamplerExtendModeToVkSamplerAddressMode(createInfo.addressMode),
            .addressModeV = SamplerExtendModeToVkSamplerAddressMode(createInfo.addressMode),
            .addressModeW = SamplerExtendModeToVkSamplerAddressMode(createInfo.addressMode),
            .mipLodBias = 0.0f,
            .anisotropyEnable = createInfo.anisotropy != SamplerAnisotropy::x1,
            .maxAnisotropy = SamplerAnisotropyToFloat32(createInfo.anisotropy),
            .compareEnable = createInfo.compareOperation != SamplerCompareOperation::None,
            .compareOp = SamplerCompareOperationToVkCompareOp(createInfo.compareOperation),
            .minLod = 0.0f,
            .maxLod = static_cast<float32>(createInfo.maxSampledLevel),
            .borderColor = SamplerBorderColorToVkBorderColor(createInfo.borderColor),
            .unnormalizedCoordinates = VK_FALSE
        };

        // Create sampler
        const VkResult result = device->GetFunctionTable().vkCreateSampler(device->GetVulkanDevice(), &samplerCreateInfo, nullptr, &sampler);
        if (result != VK_SUCCESS) HandleVulkanError(result, SR_FORMAT("Could not create sampler [{0}]", createInfo.name));

        // Assign name
        device->SetResourceName(sampler, VK_OBJECT_TYPE_SAMPLER, createInfo.name);

        // Make sampler accessible from shaders
        samplerID = device->GetResourceTable().AddSampler(sampler);
    }

    /* --- DESTRUCTOR --- */

    VulkanSampler::~VulkanSampler() noexcept
    {
        // NOTE: Samplers are only destroyed once the GPU is done with them (see DestructionScheduler), so their slots can be reused right away
        device->GetResourceTable().RemoveSampler(samplerID);

        device->GetFunctionTable().vkDestroySampler(device->GetVulkanDevice(), sampler, nullptr);
    }

}