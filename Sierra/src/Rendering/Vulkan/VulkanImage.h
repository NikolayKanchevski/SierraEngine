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
    [[nodiscard]] SIERRA_API VkImageType ImageTypeToVkImageType(ImageType type) noexcept;
    [[nodiscard]] SIERRA_API VkImageViewType ImageTypeToVkImageViewType(ImageType type, uint32 layerCount) noexcept;
    [[nodiscard]] SIERRA_API VkFormat ImageFormatToVkFormat(ImageFormat format) noexcept;
    [[nodiscard]] SIERRA_API VkImageUsageFlags ImageUsageToVkImageUsageFlags(ImageUsage usage) noexcept;
    [[nodiscard]] SIERRA_API VkSampleCountFlagBits ImageSamplingToVkSampleCountFlags(ImageSampling sampling) noexcept;
    [[nodiscard]] SIERRA_API VkComponentSwizzle ImageComponentSwizzleToVkComponentSwizzle(ImageChannelSwizzling componentSwizzle) noexcept;
    [[nodiscard]] SIERRA_API VmaMemoryUsage ImageMemoryLocationToVmaMemoryUsage(ImageMemoryLocation memoryLocation) noexcept;

    class SIERRA_API VulkanImage : public Image, public VulkanResource
    {
    public:
        /* --- CONSTRUCTORS --- */
        VulkanImage(const VulkanDevice& device, const ImageCreateInfo& createInfo);
        VulkanImage(const VulkanDevice& device, VkImage image, const ImageCreateInfo& createInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] Dimensions3D GetDimensions() const noexcept override { return dimensions; }
        [[nodiscard]] ImageFormat GetFormat() const noexcept override { return format; }

        [[nodiscard]] uint32 GetLevelCount() const noexcept override { return levelCount; }
        [[nodiscard]] uint32 GetLayerCount() const noexcept override { return layerCount; }
        [[nodiscard]] ImageSampling GetSampling() const noexcept override { return sampling; }

        [[nodiscard]] std::optional<SampledImageID> GetSampledID() const noexcept override { return sampledID; }
        [[nodiscard]] std::optional<StorageImageID> GetStorageID() const noexcept override { return storageID; }

        [[nodiscard]] VkImage GetVulkanImage() const noexcept { return image; }
        [[nodiscard]] VkImageView GetVulkanImageView() const noexcept { return imageView; }
        [[nodiscard]] VkImageAspectFlags GetVulkanAspectFlags() const noexcept { return !IsImageFormatDepth(format) ? VK_IMAGE_ASPECT_COLOR_BIT : VK_IMAGE_ASPECT_DEPTH_BIT; }

        [[nodiscard]] virtual bool IsSwapchainImage() const noexcept { return false; }

        /* --- COPY SEMANTICS --- */
        VulkanImage(const VulkanImage&) = delete;
        VulkanImage& operator=(const VulkanImage&) = delete;

        /* --- MOVE SEMANTICS --- */
        VulkanImage(VulkanImage&&) noexcept = default;
        VulkanImage& operator=(VulkanImage&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~VulkanImage() noexcept override;

    private:
        const VulkanDevice* device = nullptr;

        Dimensions3D dimensions = { };
        ImageFormat format = ImageFormat::Undefined;

        uint32 levelCount = 1;
        uint32 layerCount = 1;
        ImageSampling sampling = ImageSampling::x1;

        VkImage image = VK_NULL_HANDLE;
        VkImageView imageView = VK_NULL_HANDLE;
        VmaAllocation allocation = nullptr;

        std::optional<SampledImageID> sampledID = std::nullopt;
        std::optional<StorageImageID> storageID = std::nullopt;

    };

}
