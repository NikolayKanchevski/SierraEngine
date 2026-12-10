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
        /* --- POLLING METHODS --- */
        SwapchainResult AcquireNextImage() override;
        SwapchainResult Present(CommandBuffer& commandBuffer) override;

        /* -- GETTER METHODS --- */

        [[nodiscard]] u32 GetCurrentFrameIndex() const override { return currentFrame; }
        [[nodiscard]] u32 GetCurrentImageIndex() const override { return currentFrame; }
        [[nodiscard]] u32 GetConcurrentFrameCount() const override { return concurrentFrameCount; }

        [[nodiscard]] f32 GetScaling() const override { return static_cast<f32>(window->GetFramebufferWidth()) / static_cast<f32>(window->GetWidth()); }
        [[nodiscard]] const Image& GetImage(u32) const override { return *swapchainImage; }
        [[nodiscard]] const Window& GetWindow() const override { return *window; }

        /* --- DESTRUCTOR --- */
        ~MetalSwapchain() override;

    private:
        friend class MetalDevice;

        /* --- CONSTRUCTORS --- */
        MetalSwapchain() = default;

        /* --- PROPERTIES --- */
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
        void Resize();

    };

}
