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

    MetalSwapchain::MetalSwapchain(const MetalDevice& givenDevice, const SwapchainCreateInfo& createInfo)
        : MetalResource(createInfo.name), Swapchain(createInfo), device(&givenDevice), window(&createInfo.window)
    {
        #if SR_PLATFORM_macOS
            SR_THROW_IF(window->GetBackendType() != WindowingBackendType::Cocoa, UnexpectedTypeError(SR_FORMAT("Cannot create swapchain [{0}] using window [{1}], as its platform backend differs from [PlatformBackendType::Cocoa]", GetName(), window->GetTitle())));
            const CocoaWindow* cocoaWindow = static_cast<const CocoaWindow*>(window);
            metalLayer = reinterpret_cast<CAMetalLayer*>(cocoaWindow->GetNSView().layer);
        #elif SR_PLATFORM_iOS
            SR_THROW_IF(window->GetBackendType() != WindowingBackendType::UIKit, UnexpectedTypeError(SR_FORMAT("Cannot create swapchain [{0}] using window [{1}], as its platform backend differs from [PlatformBackendType::UIKit]", GetName(), window->GetTitle())));
            const UIKitWindow* uiKitWindow = static_cast<const UIKitWindow*>(window);
            metalLayer = reinterpret_cast<CAMetalLayer*>(uiKitWindow->GetUIView().layer);
        #endif

        // Determine concurrent frame count
        switch (createInfo.preferredBuffering)
        {
            case SwapchainBuffering::DoubleBuffering:       { concurrentFrameCount = 2; break; }
            case SwapchainBuffering::TripleBuffering:       { concurrentFrameCount = 3; break; }
        }

        // Configure Metal layer
        [metalLayer setDevice: device->GetMetalDevice()];
        [metalLayer setMaximumDrawableCount: concurrentFrameCount];
        [metalLayer setDrawsAsynchronously: YES];
        [metalLayer setDrawableSize: CGSizeMake(window->GetFramebufferWidth(), window->GetFramebufferHeight())];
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
        metalDrawable = [[metalLayer nextDrawable] retain];

        Recreate();

        // Create sync objects
        isFrameRenderedSemaphores = dispatch_semaphore_create(concurrentFrameCount);

        // Handle resizing
        windowResizeEventListenerID = window->AddEventListener<WindowResizeEvent>([this](const WindowResizeEvent&) -> bool
        {
            // Resize Metal layer (the image gets a texture of the new size once the next drawable is acquired)
            [metalLayer setDrawableSize: CGSizeMake(window->GetFramebufferWidth(), window->GetFramebufferHeight())];

            // Dispatch resize event
            GetSwapchainResizeDispatcher().DispatchEvent(Dimensions2D { window->GetFramebufferWidth(), window->GetFramebufferHeight() }, GetScaling());
            return false;
        });
    }

    /* --- POLLING METHODS --- */

    void MetalSwapchain::AcquireNextImage()
    {
        SR_THROW_IF(window->IsClosed(), InvalidOperationError(SR_FORMAT("Cannot acquire next image of swapchain [{0}], as its corresponding window [{1}] has been closed", GetName(), window->GetTitle())));

        // Wait until current frame has been presented
        dispatch_semaphore_wait(isFrameRenderedSemaphores, DISPATCH_TIME_FOREVER);

        // Acquire next drawable (the previous one is let go of first, so that the layer can reuse it)
        [metalDrawable release];
        metalDrawable = [[metalLayer nextDrawable] retain];

        // Update image
        swapchainImage->texture = metalDrawable.texture;
    }

    void MetalSwapchain::Present(CommandBuffer& commandBuffer)
    {
        SR_THROW_IF(commandBuffer.GetBackendType() != RenderingBackendType::Metal, UnexpectedTypeError(SR_FORMAT("Cannot present swapchain [{0}] using command buffer [{1}], as its backend type differs from [RenderingBackendType::Metal]", GetName(), commandBuffer.GetName())));
        const MetalCommandBuffer& metalCommandBuffer = static_cast<const MetalCommandBuffer&>(commandBuffer);

        SR_THROW_IF(window->IsClosed(), InvalidOperationError(SR_FORMAT("Cannot present swapchain [{0}], as its corresponding window [{1}] has been closed", GetName(), window->GetTitle())));
        SR_THROW_IF(metalCommandBuffer.GetCompletionSemaphoreSignalValue() == 0, InvalidOperationError(SR_FORMAT("Cannot present swapchain [{0}] using command buffer [{1}], as it has never been submitted", GetName(), metalCommandBuffer.GetName())));

        // Record presentation commands to a new command buffer (width a dependency to passed one)
        const id<MTLCommandBuffer> presentationCommandBuffer = [metalCommandBuffer.GetQueue().GetMetalCommandQueue() commandBuffer];
        device->SetResourceName(presentationCommandBuffer, SR_FORMAT("Presentation command buffer of swapchain [{0}]", GetName()));
        [presentationCommandBuffer encodeWaitForEvent: device->GetSemaphore() value: metalCommandBuffer.GetCompletionSemaphoreSignalValue()];
        [presentationCommandBuffer presentDrawable: metalDrawable];
        [presentationCommandBuffer addCompletedHandler: ^(id<MTLCommandBuffer> executedCommandBuffer)
        {
            dispatch_semaphore_signal(isFrameRenderedSemaphores);
        }];
        [presentationCommandBuffer commit];

        // Increment current frame
        currentFrame = (currentFrame + 1) % concurrentFrameCount;
    }

    /* --- DESTRUCTOR --- */

    MetalSwapchain::~MetalSwapchain() noexcept
    {
        window->RemoveEventListener<WindowResizeEvent>(windowResizeEventListenerID);

        // Reset texture of image, as it is managed externally, and we do not want to deallocate it
        swapchainImage->texture = nil;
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
            .dimensions = { static_cast<uint32>(metalLayer.drawableSize.width), static_cast<uint32>(metalLayer.drawableSize.height) },
            .format = SwapchainPixelFormatToImageFormat(metalLayer.pixelFormat),
            .usage = ImageUsage::ColorAttachment,
            .memoryLocation = ImageMemoryLocation::VRAM
        });
    }

}
