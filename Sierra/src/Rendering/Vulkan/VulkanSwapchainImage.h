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

        Dimensions2D dimensions = { };
        VkFormat format = VK_FORMAT_UNDEFINED;
    };

    class SIERRA_API VulkanSwapchainImage final : public VulkanImage
    {
    public:
        /* --- CONSTRUCTORS --- */
        VulkanSwapchainImage(const VulkanDevice& device, const VulkanSwapchainImageCreateInfo& createInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool IsSwapchainImage() const noexcept override { return true; }
        [[nodiscard]] const VulkanSemaphoreValue& GetAcquisitionSemaphoreValue() const noexcept { return acquisitionSemaphoreValue; } // Of swapchain images, which any work using them must wait for

        /* --- COPY SEMANTICS --- */
        VulkanSwapchainImage(const VulkanSwapchainImage&) = delete;
        VulkanSwapchainImage& operator=(const VulkanSwapchainImage&) = delete;

        /* --- MOVE SEMANTICS --- */
        VulkanSwapchainImage(VulkanSwapchainImage&&) noexcept = default;
        VulkanSwapchainImage& operator=(VulkanSwapchainImage&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~VulkanSwapchainImage() override = default;

    private:
        friend class VulkanSwapchain;
        VulkanSemaphoreValue acquisitionSemaphoreValue = { }; // Point at which the presentation engine was last done with it (set whenever the swapchain acquires it)

    };

}