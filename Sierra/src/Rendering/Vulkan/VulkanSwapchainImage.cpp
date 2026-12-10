//
// Created by Nikolay Kanchevski on 29.11.26.
//
#include "VulkanSwapchainImage.h"

namespace Sierra
{

    namespace
    {
        ImageFormat SwapchainVkFormatToImageFormat(const VkFormat format)
        {
            switch (format)
            {
                case VK_FORMAT_B8G8R8A8_UNORM:          return ImageFormat::B8G8R8A8_UNorm;
                case VK_FORMAT_B8G8R8A8_SRGB:           return ImageFormat::B8G8R8A8_SRGB;
                case VK_FORMAT_R8G8B8A8_UNORM:          return ImageFormat::R8G8B8A8_UNorm;
                case VK_FORMAT_R8G8B8A8_SRGB:           return ImageFormat::R8G8B8A8_SRGB;
                case VK_FORMAT_R16G16B16_UNORM:         return ImageFormat::R16G16B16_UNorm;
                case VK_FORMAT_R16G16B16_SFLOAT:        return ImageFormat::R16G16B16_Float;
                default:                                break;
            }

            return ImageFormat::Undefined;
        }
    }

    /* --- CONSTRUCTORS --- */

    VulkanSwapchainImage::VulkanSwapchainImage(const VulkanDevice& givenDevice, const VulkanSwapchainImageCreateInfo& createInfo)
        : VulkanImage(givenDevice, createInfo.image, createInfo.imageView, { .name = createInfo.name, .dimensions = createInfo.dimensions, .format = SwapchainVkFormatToImageFormat(createInfo.format), .usage = ImageUsage::SourceMemory | ImageUsage::ColorAttachment, .memoryLocation = ImageMemoryLocation::Device }) // Must match the usage swapchains are created with (see VulkanSwapchain::CreateSwapchain())
    {

    }

}
