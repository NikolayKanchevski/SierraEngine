//
// Created by Nikolay Kanchevski on 14.11.24.
//

#pragma once

#include "VulkanResource.h"
#include "../Framebuffer.h"

#include "VulkanDevice.h"
#include "VulkanImage.h"

namespace Sierra
{

    class SIERRA_API VulkanFramebuffer final : public Framebuffer, public VulkanResource
    {
    public:
        /* --- CONSTRUCTORS --- */
        VulkanFramebuffer(const VulkanDevice& device, const FramebufferCreateInfo& createInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] Dimensions2D GetDimensions() const noexcept override {  return dimensions; }

        [[nodiscard]] VkFramebuffer GetVulkanFramebuffer() const noexcept { return framebuffer; }
        [[nodiscard]] std::span<const VkClearValue> GetVulkanClearValues() const noexcept { return clearValues; }
        [[nodiscard]] std::span<const VulkanImage* const> GetSwapchainImages() const noexcept { return swapchainImages; } // Attached ones, whose acquisition rendering to them must wait for
        [[nodiscard]] VkDescriptorSet GetSubpassInputDescriptorSet(const uint32 subpassIndex) const noexcept { return subpassIndex < inputDescriptorSets.size() ? inputDescriptorSets[subpassIndex] : VK_NULL_HANDLE; } // Null for subpasses without inputs

        /* --- COPY SEMANTICS --- */
        VulkanFramebuffer(const VulkanFramebuffer&) = delete;
        VulkanFramebuffer& operator=(const VulkanFramebuffer&) = delete;

        /* --- MOVE SEMANTICS --- */
        VulkanFramebuffer(VulkanFramebuffer&&) noexcept = default;
        VulkanFramebuffer& operator=(VulkanFramebuffer&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~VulkanFramebuffer() noexcept override;

    private:
        const VulkanDevice* device;

        Dimensions2D dimensions = { };
        VkFramebuffer framebuffer = VK_NULL_HANDLE;

        std::vector<VkClearValue> clearValues = { };
        std::vector<const VulkanImage*> swapchainImages = { };

        VkDescriptorPool inputDescriptorPool = VK_NULL_HANDLE;
        std::vector<VkDescriptorSet> inputDescriptorSets = { };

    };

}