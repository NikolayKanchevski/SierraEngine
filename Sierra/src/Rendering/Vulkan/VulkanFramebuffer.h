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
        /* --- GETTER METHODS --- */
        [[nodiscard]] Dimensions2D GetDimensions() const override {  return dimensions; }

        [[nodiscard]] VkFramebuffer GetVulkanFramebuffer() const { return framebuffer; }
        [[nodiscard]] std::span<const VkClearValue> GetVulkanClearValues() const { return clearValues; }
        [[nodiscard]] std::span<const VulkanImage* const> GetSwapchainImages() const { return swapchainImages; } // Attached ones, whose acquisition rendering to them must wait for
        [[nodiscard]] VkDescriptorSet GetSubpassInputDescriptorSet(const u32 subpassIndex) const { return subpassIndex < inputDescriptorSets.size() ? inputDescriptorSets[subpassIndex] : VK_NULL_HANDLE; } // Null for subpasses without inputs

        /* --- DESTRUCTOR --- */
        ~VulkanFramebuffer() override;

    private:
        friend class VulkanDevice;

        /* --- CONSTRUCTORS --- */
        VulkanFramebuffer() = default;

        /* --- PROPERTIES --- */
        const VulkanDevice* device = nullptr;

        Dimensions2D dimensions = { };
        VkFramebuffer framebuffer = VK_NULL_HANDLE;

        std::vector<VkClearValue> clearValues = { };
        std::vector<const VulkanImage*> swapchainImages = { };

        VkDescriptorPool inputDescriptorPool = VK_NULL_HANDLE;
        std::vector<VkDescriptorSet> inputDescriptorSets = { };

    };

}