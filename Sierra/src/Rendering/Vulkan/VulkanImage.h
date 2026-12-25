//
// Created by Nikolay Kanchevski on 7.12.23.
//

#pragma once

#include "../Image.h"
#include "VulkanResource.h"

#include "VulkanDevice.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API VkImageType ImageTypeToVkImageType(ImageType type);
    [[nodiscard]] SIERRA_API VkImageViewType ImageTypeToVkImageViewType(ImageType type, u32 layerCount);
    [[nodiscard]] SIERRA_API VkFormat ImageFormatToVkFormat(ImageFormat format);
    [[nodiscard]] SIERRA_API VkImageUsageFlags ImageUsageToVkImageUsageFlags(ImageUsage usage);
    [[nodiscard]] SIERRA_API VkSampleCountFlagBits ImageSamplingToVkSampleCountFlags(ImageSampling sampling);
    [[nodiscard]] SIERRA_API VkComponentSwizzle ImageComponentSwizzleToVkComponentSwizzle(ImageChannelSwizzling componentSwizzle);
    [[nodiscard]] SIERRA_API VmaMemoryUsage ImageMemoryLocationToVmaMemoryUsage(ImageMemoryLocation memoryLocation);

    class SIERRA_API VulkanImage : public Image, public VulkanResource
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] Dimensions3D GetDimensions() const override { return dimensions; }
        [[nodiscard]] ImageFormat GetFormat() const override { return format; }

        [[nodiscard]] u32 GetLevelCount() const override { return levelCount; }
        [[nodiscard]] u32 GetLayerCount() const override { return layerCount; }

        [[nodiscard]] ImageType GetType() const override { return type; }
        [[nodiscard]] ImageUsage GetUsage() const override { return usage; }
        [[nodiscard]] ImageSampling GetSampling() const override { return sampling; }

        [[nodiscard]] VkImage GetVulkanImage() const { return image; }
        [[nodiscard]] VkImageView GetVulkanImageView() const { return imageView; }
        [[nodiscard]] VkImageAspectFlags GetVulkanAspectFlags() const { return !IsImageFormatDepth(format) ? VK_IMAGE_ASPECT_COLOR_BIT : VK_IMAGE_ASPECT_DEPTH_BIT; }

        [[nodiscard]] virtual bool IsSwapchainImage() const { return false; }

        /* --- DESTRUCTOR --- */
        ~VulkanImage() override;

    protected:
        /* --- CONSTRUCTORS --- */
        VulkanImage(const VulkanDevice& device, VkImage image, VkImageView imageView, const ImageCreateInfo& createInfo); // Of images owned elsewhere, such as by swapchains

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::optional<ImageID> GetResourceID() const override { return resourceID; }

    private:
        friend class VulkanDevice;

        /* --- CONSTRUCTORS --- */
        VulkanImage() = default;

        /* --- PROPERTIES --- */
        const VulkanDevice* device = nullptr;

        Dimensions3D dimensions = { };
        ImageFormat format = ImageFormat::Undefined;

        u32 levelCount = 1;
        u32 layerCount = 1;

        ImageSampling sampling = ImageSampling::x1;
        ImageType type = ImageType::Plane;
        ImageUsage usage = ImageUsage::Undefined;

        VkImage image = VK_NULL_HANDLE;
        VkImageView imageView = VK_NULL_HANDLE;
        VkImageView storageImageView = VK_NULL_HANDLE;
        VmaAllocation allocation = nullptr;

        std::optional<ImageID> resourceID = std::nullopt;

    };

}
