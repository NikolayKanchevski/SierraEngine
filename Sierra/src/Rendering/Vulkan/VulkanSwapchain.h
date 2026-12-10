//
// Created by Nikolay Kanchevski on 10.12.23.
//

#pragma once

#include "../Swapchain.h"
#include "VulkanResource.h"

#include "VulkanInstance.h"
#include "VulkanDevice.h"
#include "VulkanSwapchainImage.h"

namespace Sierra
{

    class SIERRA_API VulkanSwapchain final : public Swapchain, public VulkanResource
    {
    public:
        /* --- POLLING METHODS --- */
        SwapchainResult AcquireNextImage() override;
        SwapchainResult Present(CommandBuffer& commandBuffer) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] u32 GetCurrentFrameIndex() const override { return currentFrame; }
        [[nodiscard]] u32 GetCurrentImageIndex() const override { return currentImage; }
        [[nodiscard]] u32 GetConcurrentFrameCount() const override { return concurrentFrameCount; }

        [[nodiscard]] f32 GetScaling() const override;
        [[nodiscard]] const Image& GetImage(u32 frameIndex) const override;
        [[nodiscard]] const Window& GetWindow() const override { return *window; }

        /* --- DESTRUCTOR --- */
        ~VulkanSwapchain() override;

    private:
        friend class VulkanDevice;

        /* --- CONSTRUCTORS --- */
        VulkanSwapchain() = default;

        /* --- PROPERTIES --- */
        const VulkanInstance* instance = nullptr;
        const VulkanDevice* device = nullptr;
        Window* window = nullptr;

        VkSurfaceKHR surface = VK_NULL_HANDLE;
        u32 presentationQueueFamily = std::numeric_limits<u32>::max();

        SwapchainPresentationMode preferredPresentationMode = SwapchainPresentationMode::VSync;
        SwapchainBuffering preferredBuffering = SwapchainBuffering::DoubleBuffering;
        SwapchainImageMemoryType preferredImageMemoryType = SwapchainImageMemoryType::UNorm8;

        VkSwapchainKHR swapchain = VK_NULL_HANDLE;
        std::vector<std::unique_ptr<VulkanSwapchainImage>> swapchainImages = { };

        // One per frame, each converted into a point on the timeline of the presentation queue (which is only reused once that has been reached), as binary semaphores can only be waited for once
        std::vector<VkSemaphore> isImageAcquiredSemaphores = { };
        std::vector<VulkanSemaphoreValue> imageAcquisitionSemaphoreValues = { };

        // One per image, as presentation can only wait for binary semaphores, and only the image being acquired again guarantees the presentation engine is done waiting for its last one
        std::vector<VkSemaphore> isPresentationCommandBufferFreeSemaphores = { };

        u32 concurrentFrameCount = 0;

        // Framebuffer of the window the swapchain was last created for, which changes with the window's scale as well as its size
        Dimensions2D requestedFramebufferSize = { 0, 0 };
        u32 currentFrame = 0; // On the CPU
        u32 currentImage = 0; // On the GPU

        [[nodiscard]] VkResult CreateSwapchain();
        [[nodiscard]] VkResult CreateSynchronization();
        void DestroySynchronization();
        [[nodiscard]] SwapchainResult Recreate();

    };

}
