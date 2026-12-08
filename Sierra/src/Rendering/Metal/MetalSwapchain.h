//
// Created by Nikolay Kanchevski on 11.12.23.
//

#pragma once

#include "../Swapchain.h"
#include "MetalResource.h"

#include "MetalImage.h"
#include "MetalDevice.h"
#include "../../Windowing/Window.h"

namespace Sierra
{

    class SIERRA_API MetalSwapchain final : public Swapchain, public MetalResource
    {
    public:
        /* --- CONSTRUCTORS --- */
        MetalSwapchain(const MetalDevice& device, const SwapchainCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void AcquireNextImage() override;
        void Present(CommandBuffer& commandBuffer) override;

        /* -- GETTER METHODS --- */

        [[nodiscard]] u32 GetCurrentFrameIndex() const noexcept override { return currentFrame; }
        [[nodiscard]] u32 GetCurrentImageIndex() const noexcept override { return currentFrame; }
        [[nodiscard]] u32 GetConcurrentFrameCount() const noexcept override { return concurrentFrameCount; }

        [[nodiscard]] f32 GetScaling() const noexcept override { return static_cast<f32>(window->GetFramebufferWidth()) / static_cast<f32>(window->GetWidth()); }
        [[nodiscard]] const Image& GetImage(const u32 frameIndex) const override { SR_THROW_IF(frameIndex >= concurrentFrameCount, ValueOutOfRangeError(SR_FORMAT("Cannot get image [{0}] of swapchain [{1}]! Use Swapchain::GetConcurrentFrameCount() to query count", frameIndex, GetName()), frameIndex, u32(0), GetConcurrentFrameCount() - 1)); return *swapchainImage; }

        /* --- COPY SEMANTICS --- */
        MetalSwapchain(const MetalSwapchain&) = delete;
        MetalSwapchain& operator=(const MetalSwapchain&) = delete;

        /* --- MOVE SEMANTICS --- */
        MetalSwapchain(MetalSwapchain&&) noexcept = default;
        MetalSwapchain& operator=(MetalSwapchain&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~MetalSwapchain() noexcept override;

    private:
        const MetalDevice* device = nullptr;
        Window* window = nullptr;

        #if !defined(__OBJC__)
          using CAMetalLayer = void;
          using CAMetalDrawable = void;
        #endif
        CAMetalLayer* metalLayer = nil;
        id<CAMetalDrawable> metalDrawable = nil;
        std::optional<MetalImage> swapchainImage;

        EventSubscriptionID windowResizeEventListenerID;
        dispatch_semaphore_t isFrameRenderedSemaphores = nil;

        u32 currentFrame = 0;
        u32 concurrentFrameCount = 0;
        void Recreate();

    };

}
