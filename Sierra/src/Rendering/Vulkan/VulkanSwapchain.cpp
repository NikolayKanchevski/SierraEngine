//
// Created by Nikolay Kanchevski on 10.12.23.
//

#include "VulkanSwapchain.h"

#include <vulkan/vk_enum_string_helper.h>

#if SR_PLATFORM_WINDOWS
    #include "Windows/VulkanWin32Surface.h"
    constexpr VkResult (*vkCreateSurfaceKHR)(const Sierra::VulkanInstance&, const Sierra::Window&, VkSurfaceKHR&) = &Sierra::CreateVulkanWin32Surface;
#elif SR_PLATFORM_LINUX
    #include "Linux/VulkanX11Surface.h"
    #include "Linux/VulkanWaylandSurface.h"
    namespace Sierra
    {
        namespace
        {
            // Windowing backend is only known at runtime, so the surface is created for whichever one the window belongs to
            VkResult CreateVulkanLinuxSurface(const VulkanInstance& instance, const Window& window, VkSurfaceKHR& outSurface)
            {
                if (window.GetBackendType() == WindowingBackendType::Wayland) return CreateVulkanWaylandSurface(instance, window, outSurface);
                return CreateVulkanX11Surface(instance, window, outSurface);
            }
        }
    }
    constexpr VkResult (*vkCreateSurfaceKHR)(const Sierra::VulkanInstance&, const Sierra::Window&, VkSurfaceKHR&) = &Sierra::CreateVulkanLinuxSurface;
#elif SR_PLATFORM_APPLE
    #include "Apple/VulkanMetalSurface.h"
    constexpr VkResult (*vkCreateSurfaceKHR)(const Sierra::VulkanInstance&, const Sierra::Window&, VkSurfaceKHR&) = &Sierra::CreateVulkanMetalSurface;
#elif SR_PLATFORM_ANDROID
    #include "Android/VulkanGameKitSurface.h"
    constexpr VkResult (*vkCreateSurfaceKHR)(const Sierra::VulkanInstance&, const Sierra::Window&, VkSurfaceKHR&) = &Sierra::CreateVulkanGameKitSurface;
#endif

#include "VulkanCommandBuffer.h"
#include "VulkanErrors.h"

namespace Sierra
{

    namespace
    {
        SwapchainResult ReportSwapchainError(const VkResult result, const std::string_view message)
        {
            SR_ERROR("{0}: {1}", message, string_VkResult(result));
            switch (result)
            {
                case VK_ERROR_SURFACE_LOST_KHR:     return SwapchainResult::SurfaceLost;
                case VK_ERROR_DEVICE_LOST:          return SwapchainResult::DeviceLost;
                default:                            break;
            }

            return SwapchainResult::Unknown;
        }
    }

    /* --- CONSTRUCTORS --- */

    DeviceResult VulkanDevice::CreateSwapchain(const SwapchainCreateInfo& createInfo, std::unique_ptr<Swapchain>& outSwapchain) const
    {
        if (const DeviceResult result = Device::CreateSwapchain(createInfo, outSwapchain); result != DeviceResult::Success)
            return result;

        if (!IsExtensionLoaded(VK_KHR_SWAPCHAIN_EXTENSION_NAME))
        {
            SR_ERROR("Cannot create swapchain [{0}], as device [{1}] does not support presentation", createInfo.name, GetName());
            return DeviceResult::UnsupportedFeature;
        }

        std::unique_ptr<VulkanSwapchain> swapchain(new VulkanSwapchain());
        swapchain->name = createInfo.name;
        swapchain->instance = instance;
        swapchain->device = this;
        swapchain->window = &createInfo.window;
        swapchain->preferredPresentationMode = createInfo.preferredPresentationMode;
        swapchain->preferredBuffering = createInfo.preferredBuffering;
        swapchain->preferredImageMemoryType = createInfo.preferredImageMemoryType;

        if (const VkResult result = vkCreateSurfaceKHR(*instance, createInfo.window, swapchain->surface); result != VK_SUCCESS)
        {
            HandleVulkanResult(result, SR_FORMAT("Could not create surface of swapchain [{0}]", createInfo.name));
            return VkResultToDeviceResult(result);
        }

        // Find a queue which supports presentation to the surface, preferably one that also supports graphics and is the most used, as that is the one rendering to it most likely happens on (presenting from another would make every frame wait across queues)
        {
            for (u32 i = 0; i < queueDescriptions.size(); i++)
            {
                const VulkanQueueDescription& queueDescription = queueDescriptions[i];

                VkBool32 presentationSupported = VK_FALSE;
                instance->GetFunctionTable().vkGetPhysicalDeviceSurfaceSupportKHR(GetVulkanPhysicalDevice(), queueDescription.family, swapchain->surface, &presentationSupported);
                if (presentationSupported == VK_FALSE) continue;

                const auto rank = [](const VulkanQueueDescription& description) { return std::tuple(!(description.operations & QueueOperations::Graphics), -static_cast<i64>(description.referenceCount)); };
                if (swapchain->presentationQueueIndex == std::numeric_limits<u32>::max() || rank(queueDescription) < rank(queueDescriptions[swapchain->presentationQueueIndex])) swapchain->presentationQueueIndex = i;
            }
        }

        if (swapchain->presentationQueueIndex == std::numeric_limits<u32>::max())
        {
            SR_ERROR("Cannot create swapchain [{0}], as no queue of device [{1}] supports presenting to its window [{2}]", createInfo.name, GetName(), createInfo.window.GetTitle());
            return DeviceResult::UnsupportedFeature;
        }

        if (const VkResult result = swapchain->CreateSwapchain(); result != VK_SUCCESS)
        {
            HandleVulkanResult(result, SR_FORMAT("Could not create swapchain [{0}]", createInfo.name));
            return VkResultToDeviceResult(result);
        }

        if (const VkResult result = swapchain->CreateSynchronization(); result != VK_SUCCESS)
        {
            HandleVulkanResult(result, SR_FORMAT("Could not create synchronization of swapchain [{0}]", createInfo.name));
            return VkResultToDeviceResult(result);
        }

        outSwapchain = std::move(swapchain);
        return DeviceResult::Success;
    }

    /* --- POLLING METHODS --- */

    SwapchainResult VulkanSwapchain::AcquireNextImage()
    {
        if (const SwapchainResult result = Swapchain::AcquireNextImage(); result != SwapchainResult::Success)
            return result;

        // Drivers do not always report a change of framebuffer (such as when the scale of a Wayland window changes), so the swapchain is checked against it, and recreated if it differs
        if (window->GetFramebufferDimensions() != requestedFramebufferSize)
        {
            if (const SwapchainResult result = Recreate(); result != SwapchainResult::Success)
                return result;
        }

        // The acquisition semaphore of the frame was last waited for frames ago, which must have happened for it to be signalled again
        if (const VulkanSemaphoreValue& previousAcquisition = imageAcquisitionSemaphoreValues[currentFrame]; previousAcquisition.semaphore != VK_NULL_HANDLE)
        {
            const VkSemaphoreWaitInfo waitInfo
            {
                .sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO,
                .semaphoreCount = 1,
                .pSemaphores = &previousAcquisition.semaphore,
                .pValues = &previousAcquisition.value
            };

            if (const VkResult result = device->GetFunctionTable().vkWaitSemaphores(device->GetVulkanDevice(), &waitInfo, std::numeric_limits<u64>::max()); result != VK_SUCCESS) return ReportSwapchainError(result, SR_FORMAT("Could not acquire next image of swapchain [{0}], as waiting for its previous acquisition failed", GetName()));
        }

        // Acquire next image (a suboptimal swapchain can still be presented to, and is recreated after presenting)
        VkResult result = device->GetFunctionTable().vkAcquireNextImageKHR(device->GetVulkanDevice(), swapchain, std::numeric_limits<u64>::max(), isImageAcquiredSemaphores[currentFrame], VK_NULL_HANDLE, &currentImage);
        if (result == VK_ERROR_OUT_OF_DATE_KHR)
        {
            if (const SwapchainResult recreateResult = Recreate(); recreateResult != SwapchainResult::Success)
                return recreateResult;

            // Try to re-acquire next image
            result = device->GetFunctionTable().vkAcquireNextImageKHR(device->GetVulkanDevice(), swapchain, std::numeric_limits<u64>::max(), isImageAcquiredSemaphores[currentFrame], VK_NULL_HANDLE, &currentImage);
        }
        if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) return ReportSwapchainError(result, SR_FORMAT("Could not acquire next image of swapchain [{0}]", GetName()));

        // The semaphore can only be waited for once, while any number of submissions may use the image, so it is converted into a point on the timeline of the presentation queue, which they wait for instead (see VulkanCommandBuffer::WaitForImageAcquisition())
        const VulkanSemaphoreValue imageAcquiredSemaphoreValue = { .semaphore = isImageAcquiredSemaphores[currentFrame] };
        VulkanSemaphoreValue acquisitionSemaphoreValue = { };

        result = device->SubmitToQueue({ .queueIndex = presentationQueueIndex, .semaphoresToWait = { &imageAcquiredSemaphoreValue, 1 } }, acquisitionSemaphoreValue);
        if (result != VK_SUCCESS) return ReportSwapchainError(result, SR_FORMAT("Could not acquire next image of swapchain [{0}], as waiting for image [{1}] to be acquired failed", GetName(), currentImage));

        imageAcquisitionSemaphoreValues[currentFrame] = acquisitionSemaphoreValue;
        swapchainImages[currentImage]->acquisitionSemaphoreValue = acquisitionSemaphoreValue;
        return SwapchainResult::Success;
    }

    SwapchainResult VulkanSwapchain::Present(CommandBuffer& commandBuffer)
    {
        if (const SwapchainResult result = Swapchain::Present(commandBuffer); result != SwapchainResult::Success)
            return result;

        const VulkanCommandBuffer& vulkanCommandBuffer = static_cast<const VulkanCommandBuffer&>(commandBuffer);
        const VulkanSemaphoreValue& completionSemaphoreValue = vulkanCommandBuffer.GetCompletionSemaphoreValue();
        if (completionSemaphoreValue.semaphore == VK_NULL_HANDLE)
        {
            SR_ERROR("Cannot present swapchain [{0}] using command buffer [{1}], as it has never been submitted", GetName(), vulkanCommandBuffer.GetName());
            return SwapchainResult::CommandBufferNotSubmitted;
        }

        // NOTE: The image needs no transfer of ownership between queue families, as it is shared by all of them (see CreateSwapchain())

        // Presentation can only wait for binary semaphores, so completion of the command buffer is converted into the one of the image
        const VkSemaphore isPresentationCommandBufferFreeSemaphore = isPresentationCommandBufferFreeSemaphores[currentImage];
        VulkanSemaphoreValue unusedSemaphoreValue = { };

        if (const VkResult result = device->SubmitToQueue({ .queueIndex = presentationQueueIndex, .semaphoresToWait = { &completionSemaphoreValue, 1 }, .binarySemaphoresToSignal = { &isPresentationCommandBufferFreeSemaphore, 1 } }, unusedSemaphoreValue); result != VK_SUCCESS) return ReportSwapchainError(result, SR_FORMAT("Could not present swapchain [{0}], as awaiting command buffer [{1}]'s end of execution failed", GetName(), vulkanCommandBuffer.GetName()));

        // Set up presentation info
        const VkPresentInfoKHR presentInfo
        {
            .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = &isPresentationCommandBufferFreeSemaphore,
            .swapchainCount = 1,
            .pSwapchains = &swapchain,
            .pImageIndices = &currentImage,
            .pResults = nullptr
        };

        // Submit presentation queue and resize the swapchain if needed
        const VkResult result = device->PresentToQueue(presentationQueueIndex, presentInfo);
        if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) return Recreate();
        if (result != VK_SUCCESS) return ReportSwapchainError(result, SR_FORMAT("Could not present swapchain [{0}]", GetName()));

        currentFrame = (currentFrame + 1) % concurrentFrameCount;
        return SwapchainResult::Success;
    }

    /* --- GETTER METHODS --- */

    f32 VulkanSwapchain::GetScaling() const
    {
        return glm::max(1.0f, static_cast<f32>(swapchainImages[currentImage]->GetWidth()) / static_cast<f32>(window->GetWidth()));
    }

    const Image& VulkanSwapchain::GetImage(const u32 frameIndex) const
    {
        return *swapchainImages[frameIndex];
    }

    /* --- POLLING METHODS --- */

    VkResult VulkanSwapchain::CreateSwapchain()
    {
        // Retrieve supported format count
        u32 supportedFormatCount = 0;
        instance->GetFunctionTable().vkGetPhysicalDeviceSurfaceFormatsKHR(device->GetVulkanPhysicalDevice(), surface, &supportedFormatCount, nullptr);
        if (supportedFormatCount == 0) return VK_ERROR_FORMAT_NOT_SUPPORTED;

        // Retrieve supported formats
        std::vector<VkSurfaceFormatKHR> supportedFormats(supportedFormatCount);
        instance->GetFunctionTable().vkGetPhysicalDeviceSurfaceFormatsKHR(device->GetVulkanPhysicalDevice(), surface, &supportedFormatCount, supportedFormats.data());

        // Depending on user's preference, see which formats work
        std::vector<VkFormat> formatsToTry;
        switch (preferredImageMemoryType)
        {
            case SwapchainImageMemoryType::UNorm8:      { formatsToTry = { VK_FORMAT_B8G8R8A8_UNORM, VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R16G16B16_UNORM, VK_FORMAT_R16G16B16_SFLOAT }; break; }
            case SwapchainImageMemoryType::SRGB8:       { formatsToTry = { VK_FORMAT_B8G8R8A8_SRGB, VK_FORMAT_R8G8B8A8_SRGB };                                                          break; }
            case SwapchainImageMemoryType::UNorm16:     { formatsToTry = { VK_FORMAT_R16G16B16_UNORM, VK_FORMAT_R16G16B16_SFLOAT };                                                     break; }
        }

        // Try to find a format that satisfies user's needs
        VkSurfaceFormatKHR selectedFormat = { .format = supportedFormats[0].format, .colorSpace = supportedFormats[0].colorSpace };
        for (const VkFormat format : formatsToTry)
        {
            const auto iterator = std::ranges::find_if(supportedFormats, [format](const VkSurfaceFormatKHR surfaceFormat) -> bool { return surfaceFormat.format == format && surfaceFormat.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR; });
            if (iterator != supportedFormats.end())
            {
                selectedFormat.format = format;
                break;
            }
        }

        // Retrieve supported present mode count
        u32 supportedPresentModeCount = 0;
        instance->GetFunctionTable().vkGetPhysicalDeviceSurfacePresentModesKHR(device->GetVulkanPhysicalDevice(), surface, &supportedPresentModeCount, nullptr);

        // Retrieve supported present modes
        std::vector<VkPresentModeKHR> supportedPresentModes(supportedPresentModeCount);
        instance->GetFunctionTable().vkGetPhysicalDeviceSurfacePresentModesKHR(device->GetVulkanPhysicalDevice(), surface, &supportedPresentModeCount, supportedPresentModes.data());

        #if !SR_PLATFORM_MOBILE
            constexpr VkPresentModeKHR VSYNC_PRESENT_MODE = VK_PRESENT_MODE_MAILBOX_KHR; // VSync with no tearing, no GPU idling, low latency, and high energy consumption
        #else
            constexpr VkPresentModeKHR VSYNC_PRESENT_MODE = VK_PRESENT_MODE_FIFO_KHR; // VSync with no tearing, low GPU idling, moderate latency, minimal energy consumption
        #endif

        // Select a present mode in regard to requested
        VkPresentModeKHR selectedPresentMode = VK_PRESENT_MODE_FIFO_KHR; // FIFO is guaranteed to be supported
        for (const VkPresentModeKHR presentMode : supportedPresentModes)
        {
            if ((preferredPresentationMode == SwapchainPresentationMode::Immediate && presentMode == VK_PRESENT_MODE_IMMEDIATE_KHR) || (preferredPresentationMode == SwapchainPresentationMode::VSync && presentMode == VSYNC_PRESENT_MODE)) // Immediate has possible tearing, no GPU idling, minimal latency, and high energy consumption
            {
                selectedPresentMode = presentMode;
                break;
            }
        }

        // Get surface capabilities
        VkSurfaceCapabilitiesKHR surfaceCapabilities = { };
        instance->GetFunctionTable().vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device->GetVulkanPhysicalDevice(), surface, &surfaceCapabilities);

        // Determine concurrent image count in regard to requested
        u32 preferredConcurrentFrameCount = 0;
        switch (preferredBuffering)
        {
            case SwapchainBuffering::DoubleBuffering:       { preferredConcurrentFrameCount = 2; break; }
            case SwapchainBuffering::TripleBuffering:       { preferredConcurrentFrameCount = 3; break; }
        }
        preferredConcurrentFrameCount = glm::clamp(preferredConcurrentFrameCount, surfaceCapabilities.minImageCount, glm::max(surfaceCapabilities.minImageCount, surfaceCapabilities.maxImageCount));

        // Remember which framebuffer the swapchain is created for, so that a change of it is noticed
        requestedFramebufferSize = window->GetFramebufferDimensions();

        // Images are shared by every family the device has queues of, as rendering to them may happen on a different one than presenting them does, which would otherwise require transferring their ownership in between
        std::vector<u32> queueFamilies = { };
        for (const VulkanQueueDescription& queueDescription : device->GetQueueDescriptions())
        {
            if (!std::ranges::contains(queueFamilies, queueDescription.family))
            {
                queueFamilies.emplace_back(queueDescription.family);
            }
        }

        // Set up swapchain creation info
        const VkSwapchainCreateInfoKHR swapchainCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
            .surface = surface,
            .minImageCount = preferredConcurrentFrameCount,
            .imageFormat = selectedFormat.format,
            .imageColorSpace = selectedFormat.colorSpace,
            .imageExtent = {
                .width = glm::clamp(window->GetFramebufferWidth(), surfaceCapabilities.minImageExtent.width, surfaceCapabilities.maxImageExtent.width),
                .height = glm::clamp(window->GetFramebufferHeight(), surfaceCapabilities.minImageExtent.height, surfaceCapabilities.maxImageExtent.height)
            },
            .imageArrayLayers = 1,
            .imageUsage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
            .imageSharingMode = queueFamilies.size() > 1 ? VK_SHARING_MODE_CONCURRENT : VK_SHARING_MODE_EXCLUSIVE,
            .queueFamilyIndexCount = queueFamilies.size() > 1 ? static_cast<u32>(queueFamilies.size()) : 0,
            .pQueueFamilyIndices = queueFamilies.size() > 1 ? queueFamilies.data() : nullptr,
            .preTransform = surfaceCapabilities.currentTransform,
            .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
            .presentMode = selectedPresentMode,
            .clipped = VK_TRUE,
            .oldSwapchain = swapchain
        };

        // Create swapchain
        VkResult result = device->GetFunctionTable().vkCreateSwapchainKHR(device->GetVulkanDevice(), &swapchainCreateInfo, nullptr, &swapchain);

        // Old swapchain is retired even if creation fails
        if (swapchainCreateInfo.oldSwapchain != VK_NULL_HANDLE) device->GetFunctionTable().vkDestroySwapchainKHR(device->GetVulkanDevice(), swapchainCreateInfo.oldSwapchain, nullptr);
        if (result != VK_SUCCESS)
        {
            swapchain = VK_NULL_HANDLE;
            return result;
        }
        device->SetResourceName(swapchain, VK_OBJECT_TYPE_SWAPCHAIN_KHR, GetName());

        // Get actual concurrent image count
        concurrentFrameCount = 0;
        device->GetFunctionTable().vkGetSwapchainImagesKHR(device->GetVulkanDevice(), swapchain, &concurrentFrameCount, nullptr);

        // Get swapchain images
        std::vector<VkImage> vulkanSwapchainImages(concurrentFrameCount);
        device->GetFunctionTable().vkGetSwapchainImagesKHR(device->GetVulkanDevice(), swapchain, &concurrentFrameCount, vulkanSwapchainImages.data());

        // Clear out old images if any
        swapchainImages.clear();
        swapchainImages.reserve(concurrentFrameCount);

        // Create image implementations, whose views are created here, as the images are owned by the swapchain
        for (size i = 0; i < concurrentFrameCount; i++)
        {
            const VkImageViewCreateInfo imageViewCreateInfo
            {
                .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
                .image = vulkanSwapchainImages[i],
                .viewType = VK_IMAGE_VIEW_TYPE_2D,
                .format = swapchainCreateInfo.imageFormat,
                .subresourceRange = {
                    .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                    .baseMipLevel = 0,
                    .levelCount = 1,
                    .baseArrayLayer = 0,
                    .layerCount = 1
                }
            };

            VkImageView imageView = VK_NULL_HANDLE;
            result = device->GetFunctionTable().vkCreateImageView(device->GetVulkanDevice(), &imageViewCreateInfo, nullptr, &imageView);
            if (result != VK_SUCCESS) return result;

            const std::string imageName = SR_FORMAT("Image [{0}] of swapchain [{1}]", i, GetName());
            device->SetResourceName(vulkanSwapchainImages[i], VK_OBJECT_TYPE_IMAGE, imageName);
            device->SetResourceName(imageView, VK_OBJECT_TYPE_IMAGE_VIEW, SR_FORMAT("Image view of image [{0}]", imageName));

            swapchainImages.emplace_back(new VulkanSwapchainImage(*device, VulkanSwapchainImageCreateInfo
            {
                .name = imageName,
                .image = vulkanSwapchainImages[i],
                .imageView = imageView,
                .dimensions = { swapchainCreateInfo.imageExtent.width, swapchainCreateInfo.imageExtent.height },
                .format = swapchainCreateInfo.imageFormat
            }));
        }

        return VK_SUCCESS;
    }

    VkResult VulkanSwapchain::CreateSynchronization()
    {
        // Set up semaphore create info
        constexpr VkSemaphoreCreateInfo semaphoreCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO
        };

        // Create acquisition semaphores (one per frame)
        isImageAcquiredSemaphores.resize(concurrentFrameCount);
        imageAcquisitionSemaphoreValues.assign(concurrentFrameCount, { });
        for (size i = 0; i < isImageAcquiredSemaphores.size(); i++)
        {
            if (const VkResult result = device->GetFunctionTable().vkCreateSemaphore(device->GetVulkanDevice(), &semaphoreCreateInfo, nullptr, &isImageAcquiredSemaphores[i]); result != VK_SUCCESS) return result;
            device->SetResourceName(isImageAcquiredSemaphores[i], VK_OBJECT_TYPE_SEMAPHORE, SR_FORMAT("Image free semaphore [{0}] of swapchain [{1}]", i, GetName()));
        }

        // Create presentation semaphores (one per image)
        isPresentationCommandBufferFreeSemaphores.resize(swapchainImages.size());
        for (size i = 0; i < isPresentationCommandBufferFreeSemaphores.size(); i++)
        {
            if (const VkResult result = device->GetFunctionTable().vkCreateSemaphore(device->GetVulkanDevice(), &semaphoreCreateInfo, nullptr, &isPresentationCommandBufferFreeSemaphores[i]); result != VK_SUCCESS) return result;
            device->SetResourceName(isPresentationCommandBufferFreeSemaphores[i], VK_OBJECT_TYPE_SEMAPHORE, SR_FORMAT("Presentation command buffer ready semaphore of image [{0}] of swapchain [{1}]", i, GetName()));
        }

        return VK_SUCCESS;
    }

    void VulkanSwapchain::DestroySynchronization()
    {
        for (const VkSemaphore semaphore : isImageAcquiredSemaphores) device->GetFunctionTable().vkDestroySemaphore(device->GetVulkanDevice(), semaphore, nullptr);
        isImageAcquiredSemaphores.clear();
        imageAcquisitionSemaphoreValues.clear();

        for (const VkSemaphore semaphore : isPresentationCommandBufferFreeSemaphores) device->GetFunctionTable().vkDestroySemaphore(device->GetVulkanDevice(), semaphore, nullptr);
        isPresentationCommandBufferFreeSemaphores.clear();
    }

    SwapchainResult VulkanSwapchain::Recreate()
    {
        while (window->IsMinimized() && !window->IsClosed())
        {
            window->Update();
        }

        // Window may have been closed while it was being waited on (such as from the taskbar, while minimized), after which there is nothing left to present to
        if (window->IsClosed()) return SwapchainResult::WindowClosed;

        // Rendering to, and presenting, the images (as well as converting semaphores of them) may happen on any queue, all of which must be done using them, and their semaphores, before they are replaced
        device->WaitForQueuesIdle();
        DestroySynchronization();

        // The image count may differ, which the semaphores of every image depend on
        if (const VkResult result = CreateSwapchain(); result != VK_SUCCESS) return ReportSwapchainError(result, SR_FORMAT("Could not recreate swapchain [{0}]", GetName()));

        if (const VkResult result = CreateSynchronization(); result != VK_SUCCESS) return ReportSwapchainError(result, SR_FORMAT("Could not recreate synchronization of swapchain [{0}]", GetName()));
        currentFrame = 0;

        GetSwapchainResizeDispatcher().DispatchEvent(swapchainImages[0]->GetDimensions(), GetScaling());
        return SwapchainResult::Success;
    }

    /* --- DESTRUCTOR --- */

    VulkanSwapchain::~VulkanSwapchain()
    {
        // Presentations, and conversions of semaphores, are not part of any command buffer, so they are not covered by waiting for those
        device->WaitForQueuesIdle();

        device->GetFunctionTable().vkDestroySwapchainKHR(device->GetVulkanDevice(), swapchain, nullptr);
        DestroySynchronization();

        instance->GetFunctionTable().vkDestroySurfaceKHR(instance->GetVulkanInstance(), surface, nullptr);
    }

}
