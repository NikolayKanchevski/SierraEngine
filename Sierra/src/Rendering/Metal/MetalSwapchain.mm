//
// Created by Nikolay Kanchevski on 11.12.23.
//

#include "MetalSwapchain.h"

#include <QuartzCore/QuartzCore.h>

#include "MetalCommandBuffer.h"
#if SR_PLATFORM_macOS
    #include "../../Windowing/macOS/CocoaWindow.h"
#elif SR_PLATFORM_iOS
    #include "../../Windowing/iOS/UIKitWindow.h"
#endif

namespace Sierra
{

    namespace
    {
        ImageFormat SwapchainPixelFormatToImageFormat(const MTLPixelFormat format)
        {
            switch (format)
            {
                case MTLPixelFormatBGRA8Unorm:          return ImageFormat::B8G8R8A8_UNorm;
                case MTLPixelFormatBGRA8Unorm_sRGB:     return ImageFormat::B8G8R8A8_SRGB;
                case MTLPixelFormatRGBA16Float:         return ImageFormat::R16G16B16A16_Float;
                default:                                break;
            }

            return ImageFormat::Undefined;
        }
    }

    /* --- CONSTRUCTORS --- */

    DeviceResult MetalDevice::CreateSwapchain(const SwapchainCreateInfo& createInfo, std::unique_ptr<Swapchain>& outSwapchain) const
    {
        if (const DeviceResult result = Device::CreateSwapchain(createInfo, outSwapchain); result != DeviceResult::Success)
            return result;

        std::unique_ptr<MetalSwapchain> swapchain(new MetalSwapchain());
        swapchain->name = createInfo.name;
        swapchain->device = this;
        swapchain->window = &createInfo.window;

        #if SR_PLATFORM_macOS
            const CocoaWindow& cocoaWindow = static_cast<const CocoaWindow&>(createInfo.window);
            swapchain->metalLayer = reinterpret_cast<CAMetalLayer*>(cocoaWindow.GetNSView().layer);
        #elif SR_PLATFORM_iOS
            const UIKitWindow& uiKitWindow = static_cast<const UIKitWindow&>(createInfo.window);
            swapchain->metalLayer = reinterpret_cast<CAMetalLayer*>(uiKitWindow.GetUIView().layer);
        #endif

        // Determine concurrent frame count
        switch (createInfo.preferredBuffering)
        {
            case SwapchainBuffering::DoubleBuffering:       { swapchain->concurrentFrameCount = 2; break; }
            case SwapchainBuffering::TripleBuffering:       { swapchain->concurrentFrameCount = 3; break; }
        }

        // Configure Metal layer
        CAMetalLayer* const metalLayer = swapchain->metalLayer;
        [metalLayer setDevice: GetMetalDevice()];
        [metalLayer setMaximumDrawableCount: swapchain->concurrentFrameCount];
        [metalLayer setDrawsAsynchronously: YES];
        [metalLayer setDrawableSize: CGSizeMake(createInfo.window.GetFramebufferWidth(), createInfo.window.GetFramebufferHeight())];
        switch (createInfo.preferredImageMemoryType) // These formats are guaranteed to be supported
        {
            case SwapchainImageMemoryType::UNorm8:      { [metalLayer setPixelFormat: MTLPixelFormatBGRA8Unorm ];      break; }
            case SwapchainImageMemoryType::SRGB8:       { [metalLayer setPixelFormat: MTLPixelFormatBGRA8Unorm_sRGB ]; break; }
            case SwapchainImageMemoryType::UNorm16:     { [metalLayer setPixelFormat: MTLPixelFormatRGBA16Float];      break; }
        }
        #if SR_PLATFORM_macOS
            [metalLayer setDisplaySyncEnabled: createInfo.preferredPresentationMode == SwapchainPresentationMode::VSync]; // This is only present on macOS
        #endif
        // Drawables are autoreleased, while they are kept past the frame they are acquired in (such as when the window is resized), so they are retained
        swapchain->metalDrawable = [[metalLayer nextDrawable] retain];

        swapchain->Recreate();

        // Create sync objects
        swapchain->isFrameRenderedSemaphores = dispatch_semaphore_create(swapchain->concurrentFrameCount);

        // Handle resizing
        MetalSwapchain* const resizedSwapchain = swapchain.get();
        swapchain->windowResizeEventListenerID = createInfo.window.AddEventListener<WindowResizeEvent>([resizedSwapchain](const WindowResizeEvent&) -> bool
        {
            resizedSwapchain->Resize();
            return false;
        });

        outSwapchain = std::move(swapchain);
        return DeviceResult::Success;
    }

    /* --- POLLING METHODS --- */

    SwapchainResult MetalSwapchain::AcquireNextImage()
    {
        if (const SwapchainResult result = Swapchain::AcquireNextImage(); result != SwapchainResult::Success)
            return result;

        // Wait until current frame has been presented
        dispatch_semaphore_wait(isFrameRenderedSemaphores, DISPATCH_TIME_FOREVER);

        // Acquire next drawable (the previous one is let go of first, so that the layer can reuse it)
        [metalDrawable release];
        metalDrawable = [[metalLayer nextDrawable] retain];

        // Update image
        swapchainImage->texture = metalDrawable.texture;
        return SwapchainResult::Success;
    }

    SwapchainResult MetalSwapchain::Present(CommandBuffer& commandBuffer)
    {
        if (const SwapchainResult result = Swapchain::Present(commandBuffer); result != SwapchainResult::Success)
            return result;

        const MetalCommandBuffer& metalCommandBuffer = static_cast<const MetalCommandBuffer&>(commandBuffer);
        if (metalCommandBuffer.GetCompletionSemaphoreValue().semaphore == nil)
        {
            SR_ERROR("Cannot present swapchain [{0}] using command buffer [{1}], as it has never been submitted", GetName(), metalCommandBuffer.GetName());
            return SwapchainResult::CommandBufferNotSubmitted;
        }

        // Record presentation commands to a new command buffer (width a dependency to passed one)
        const id<MTLCommandBuffer> presentationCommandBuffer = [metalCommandBuffer.GetQueue().GetMetalCommandQueue() commandBuffer];
        device->SetResourceName(presentationCommandBuffer, SR_FORMAT("Presentation command buffer of swapchain [{0}]", GetName()));
        [presentationCommandBuffer encodeWaitForEvent: metalCommandBuffer.GetCompletionSemaphoreValue().semaphore value: metalCommandBuffer.GetCompletionSemaphoreValue().value];
        [presentationCommandBuffer presentDrawable: metalDrawable];
        [presentationCommandBuffer addCompletedHandler: ^(id<MTLCommandBuffer> executedCommandBuffer)
        {
            dispatch_semaphore_signal(isFrameRenderedSemaphores);
        }];
        [presentationCommandBuffer commit];

        // Increment current frame
        currentFrame = (currentFrame + 1) % concurrentFrameCount;
        return SwapchainResult::Success;
    }

    /* --- DESTRUCTOR --- */

    MetalSwapchain::~MetalSwapchain()
    {
        window->RemoveEventListener<WindowResizeEvent>(windowResizeEventListenerID);

        // Reset texture of image, as it is managed externally, and we do not want to deallocate it
        if (swapchainImage.has_value()) swapchainImage->texture = nil;
        [metalDrawable release];
    }

    /* --- PRIVATE METHODS --- */

    void MetalSwapchain::Recreate()
    {
        // Recreate image with new dimensions
        if (swapchainImage.has_value()) swapchainImage->texture = nil;
        swapchainImage.emplace(*device, metalDrawable.texture, ImageCreateInfo
        {
            .name = SR_FORMAT("Image of Swapchain [{0}]", GetName()),
            .dimensions = { static_cast<u32>(metalLayer.drawableSize.width), static_cast<u32>(metalLayer.drawableSize.height) },
            .format = SwapchainPixelFormatToImageFormat(metalLayer.pixelFormat),
            .usage = ImageUsage::ColorAttachment,
            .memoryLocation = ImageMemoryLocation::Device
        });
    }

    void MetalSwapchain::Resize()
    {
        // Resize Metal layer (the image gets a texture of the new size once the next drawable is acquired)
        [metalLayer setDrawableSize: CGSizeMake(window->GetFramebufferWidth(), window->GetFramebufferHeight())];
        GetSwapchainResizeDispatcher().DispatchEvent(Dimensions2D { window->GetFramebufferWidth(), window->GetFramebufferHeight() }, GetScaling());
    }

}
