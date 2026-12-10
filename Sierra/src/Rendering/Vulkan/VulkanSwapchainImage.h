//
// Created by Nikolay Kanchevski on 29.11.26.
//

#pragma once

#include "VulkanImage.h"

namespace Sierra
{

    struct VulkanSwapchainImageCreateInfo
    {
        std::string_view name = "Swapchain Image";
        VkImage image = VK_NULL_HANDLE;
        VkImageView imageView = VK_NULL_HANDLE;

        Dimensions2D dimensions = { };
        VkFormat format = VK_FORMAT_UNDEFINED;
    };

    class SIERRA_API VulkanSwapchainImage final : public VulkanImage
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] bool IsSwapchainImage() const override { return true; }
        [[nodiscard]] const VulkanSemaphoreValue& GetAcquisitionSemaphoreValue() const { return acquisitionSemaphoreValue; } // Of swapchain images, which any work using them must wait for

    private:
        friend class VulkanSwapchain;

        /* --- CONSTRUCTORS --- */
        VulkanSwapchainImage(const VulkanDevice& device, const VulkanSwapchainImageCreateInfo& createInfo);

        /* --- PROPERTIES --- */
        VulkanSemaphoreValue acquisitionSemaphoreValue = { }; // Point at which the presentation engine was last done with it (set whenever the swapchain acquires it)

    };

}