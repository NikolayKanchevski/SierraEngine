//
// Created by Nikolay Kanchevski on 7.12.23.
//

#include "VulkanImage.h"

#include "VulkanErrors.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    VkImageType ImageTypeToVkImageType(const ImageType type)
    {
        switch (type)
        {
            case ImageType::Line:           return VK_IMAGE_TYPE_1D;
            case ImageType::Plane:
            case ImageType::Cube:           return VK_IMAGE_TYPE_2D;
            case ImageType::Volume:         return VK_IMAGE_TYPE_3D;
        }

        std::unreachable();
    }

    VkImageViewType ImageTypeToVkImageViewType(const ImageType type, const u32 layerCount)
    {
        switch (type)
        {
            case ImageType::Line:           return layerCount == 1 ? VK_IMAGE_VIEW_TYPE_1D : VK_IMAGE_VIEW_TYPE_1D_ARRAY;
            case ImageType::Plane:          return layerCount == 1 ? VK_IMAGE_VIEW_TYPE_2D : VK_IMAGE_VIEW_TYPE_2D_ARRAY;
            case ImageType::Volume:         return VK_IMAGE_VIEW_TYPE_3D;
            case ImageType::Cube:           return layerCount / 6 == 1 ? VK_IMAGE_VIEW_TYPE_CUBE : VK_IMAGE_VIEW_TYPE_CUBE_ARRAY;
        }

        return VK_IMAGE_VIEW_TYPE_2D;
    }

    VkFormat ImageFormatToVkFormat(const ImageFormat format)
    {
        using enum ImageFormat;

        switch (format)
        {
            case Undefined:                             return VK_FORMAT_UNDEFINED;

            case R8_Int:                                return VK_FORMAT_R8_SINT;
            case R8_UInt:                               return VK_FORMAT_R8_UINT;
            case R8_Norm:                               return VK_FORMAT_R8_SNORM;
            case R8_UNorm:                              return VK_FORMAT_R8_UNORM;
            case R8_SRGB:                               return VK_FORMAT_R8_SRGB;
            case R8G8_Int:                              return VK_FORMAT_R8G8_SINT;
            case R8G8_UInt:                             return VK_FORMAT_R8G8_UINT;
            case R8G8_Norm:                             return VK_FORMAT_R8G8_SNORM;
            case R8G8_UNorm:                            return VK_FORMAT_R8G8_UNORM;
            case R8G8_SRGB:                             return VK_FORMAT_R8G8_SRGB;
            case R8G8B8_Int:                            return VK_FORMAT_R8G8B8_SINT;
            case R8G8B8_UInt:                           return VK_FORMAT_R8G8B8_UINT;
            case R8G8B8_Norm:                           return VK_FORMAT_R8G8B8_SNORM;
            case R8G8B8_UNorm:                          return VK_FORMAT_R8G8B8_UNORM;
            case R8G8B8_SRGB:                           return VK_FORMAT_R8G8B8_SRGB;
            case R8G8B8A8_Int:                          return VK_FORMAT_R8G8B8A8_SINT;
            case R8G8B8A8_UInt:                         return VK_FORMAT_R8G8B8A8_UINT;
            case R8G8B8A8_Norm:                         return VK_FORMAT_R8G8B8A8_SNORM;
            case R8G8B8A8_UNorm:                        return VK_FORMAT_R8G8B8A8_UNORM;
            case R8G8B8A8_SRGB:                         return VK_FORMAT_R8G8B8A8_SRGB;

            case R16_Int:                               return VK_FORMAT_R16_SINT;
            case R16_UInt:                              return VK_FORMAT_R16_UINT;
            case R16_Norm:                              return VK_FORMAT_R16_SNORM;
            case R16_UNorm:                             return VK_FORMAT_R16_UNORM;
            case R16_Float:                             return VK_FORMAT_R16_SFLOAT;
            case R16G16_Int:                            return VK_FORMAT_R16G16_SINT;
            case R16G16_UInt:                           return VK_FORMAT_R16G16_UINT;
            case R16G16_Norm:                           return VK_FORMAT_R16G16_SNORM;
            case R16G16_UNorm:                          return VK_FORMAT_R16G16_UNORM;
            case R16G16_Float:                          return VK_FORMAT_R16G16_SFLOAT;
            case R16G16B16_Int:                         return VK_FORMAT_R16G16B16_SINT;
            case R16G16B16_UInt:                        return VK_FORMAT_R16G16B16_UINT;
            case R16G16B16_Norm:                        return VK_FORMAT_R16G16B16_SNORM;
            case R16G16B16_UNorm:                       return VK_FORMAT_R16G16B16_UNORM;
            case R16G16B16_Float:                       return VK_FORMAT_R16G16B16_SFLOAT;
            case R16G16B16A16_Int:                      return VK_FORMAT_R16G16B16A16_SINT;
            case R16G16B16A16_UInt:                     return VK_FORMAT_R16G16B16A16_UINT;
            case R16G16B16A16_Norm:                     return VK_FORMAT_R16G16B16A16_SNORM;
            case R16G16B16A16_UNorm:                    return VK_FORMAT_R16G16B16A16_UNORM;
            case R16G16B16A16_Float:                    return VK_FORMAT_R16G16B16A16_SFLOAT;

            case R32_Int:                               return VK_FORMAT_R32_SINT;
            case R32_UInt:                              return VK_FORMAT_R32_UINT;
            case R32_Float:                             return VK_FORMAT_R32_SFLOAT;
            case R32G32_Int:                            return VK_FORMAT_R32G32_SINT;
            case R32G32_UInt:                           return VK_FORMAT_R32G32_UINT;
            case R32G32_Float:                          return VK_FORMAT_R32G32_SFLOAT;
            case R32G32B32_Int:                         return VK_FORMAT_R32G32B32_SINT;
            case R32G32B32_UInt:                        return VK_FORMAT_R32G32B32_UINT;
            case R32G32B32_Float:                       return VK_FORMAT_R32G32B32_SFLOAT;
            case R32G32B32A32_Int:                      return VK_FORMAT_R32G32B32A32_SINT;
            case R32G32B32A32_UInt:                     return VK_FORMAT_R32G32B32A32_UINT;
            case R32G32B32A32_Float:                    return VK_FORMAT_R32G32B32A32_SFLOAT;

            case R64_Int:                               return VK_FORMAT_R64_SINT;
            case R64_UInt:                              return VK_FORMAT_R64_UINT;
            case R64_Float:                             return VK_FORMAT_R64_SFLOAT;
            case R64G64_Int:                            return VK_FORMAT_R64G64_SINT;
            case R64G64_UInt:                           return VK_FORMAT_R64G64_UINT;
            case R64G64_Float:                          return VK_FORMAT_R64G64_SFLOAT;
            case R64G64B64_Int:                         return VK_FORMAT_R64G64B64_SINT;
            case R64G64B64_UInt:                        return VK_FORMAT_R64G64B64_UINT;
            case R64G64B64_Float:                       return VK_FORMAT_R64G64B64_SFLOAT;
            case R64G64B64A64_Int:                      return VK_FORMAT_R64G64B64A64_SINT;
            case R64G64B64A64_UInt:                     return VK_FORMAT_R64G64B64A64_UINT;
            case R64G64B64A64_Float:                    return VK_FORMAT_R64G64B64A64_SFLOAT;

            case D16_UNorm:                             return VK_FORMAT_D16_UNORM;
            case D32_Float:                             return VK_FORMAT_D32_SFLOAT;

            case B8G8R8A8_UNorm:                        return VK_FORMAT_B8G8R8A8_UNORM;
            case B8G8R8A8_SRGB:                         return VK_FORMAT_B8G8R8A8_SRGB;

            case BC1_RGB_UNorm:                         return VK_FORMAT_BC1_RGB_UNORM_BLOCK;
            case BC1_RGB_SRGB:                          return VK_FORMAT_BC1_RGB_SRGB_BLOCK;
            case BC1_RGBA_UNorm:                        return VK_FORMAT_BC1_RGBA_UNORM_BLOCK;
            case BC1_RGBA_SRGB:                         return VK_FORMAT_BC1_RGBA_SRGB_BLOCK;
            case BC3_RGBA_UNorm:                        return VK_FORMAT_BC3_UNORM_BLOCK;
            case BC3_RGBA_SRGB:                         return VK_FORMAT_BC3_SRGB_BLOCK;
            case BC4_R_Norm:                            return VK_FORMAT_BC4_SNORM_BLOCK;
            case BC4_R_UNorm:                           return VK_FORMAT_BC4_UNORM_BLOCK;
            case BC5_RG_Norm:                           return VK_FORMAT_BC5_SNORM_BLOCK;
            case BC5_RG_UNorm:                          return VK_FORMAT_BC5_UNORM_BLOCK;
            case BC6_HDR_RGB_Float:                     return VK_FORMAT_BC6H_SFLOAT_BLOCK;
            case BC6_HDR_RGB_UFloat:                    return VK_FORMAT_BC6H_UFLOAT_BLOCK;
            case BC7_RGB_UNorm:             
            case BC7_RGBA_UNorm:                        return VK_FORMAT_BC7_UNORM_BLOCK;
            case BC7_RGB_SRGB:             
            case BC7_RGBA_SRGB:                         return VK_FORMAT_BC7_SRGB_BLOCK;

            case ASTC_4x4_UNorm:                        return VK_FORMAT_ASTC_4x4_UNORM_BLOCK;
            case ASTC_4x4_SRGB:                         return VK_FORMAT_ASTC_4x4_SRGB_BLOCK;
            case ASTC_8x8_UNorm:                        return VK_FORMAT_ASTC_8x8_UNORM_BLOCK;
            case ASTC_8x8_SRGB:                         return VK_FORMAT_ASTC_8x8_SRGB_BLOCK;
        }

        std::unreachable();
    }

    VkImageUsageFlags ImageUsageToVkImageUsageFlags(const ImageUsage usage)
    {
        VkImageUsageFlags usageFlags = 0;
        if (usage & ImageUsage::SourceMemory)               usageFlags |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        if (usage & ImageUsage::DestinationMemory)          usageFlags |= VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        if (usage & ImageUsage::Storage)                    usageFlags |= VK_IMAGE_USAGE_STORAGE_BIT;
        if (usage & ImageUsage::Sample)                     usageFlags |= VK_IMAGE_USAGE_SAMPLED_BIT;
        if (usage & ImageUsage::Filter)                     usageFlags |= VK_IMAGE_USAGE_SAMPLED_BIT;
        if (usage & ImageUsage::ColorAttachment)            usageFlags |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        if (usage & ImageUsage::DepthAttachment)            usageFlags |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
        if (usage & ImageUsage::InputAttachment)            usageFlags |= VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT;
        if (usage & ImageUsage::TransientAttachment)        usageFlags |= VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT;
        return usageFlags;
    }

    VkSampleCountFlagBits ImageSamplingToVkSampleCountFlags(const ImageSampling sampling)
    {
        switch (sampling)
        {
            case ImageSampling::x1:         return VK_SAMPLE_COUNT_1_BIT;
            case ImageSampling::x2:         return VK_SAMPLE_COUNT_2_BIT;
            case ImageSampling::x4:         return VK_SAMPLE_COUNT_4_BIT;
            case ImageSampling::x8:         return VK_SAMPLE_COUNT_8_BIT;
            case ImageSampling::x16:        return VK_SAMPLE_COUNT_16_BIT;
            case ImageSampling::x32:        return VK_SAMPLE_COUNT_32_BIT;
            case ImageSampling::x64:        return VK_SAMPLE_COUNT_64_BIT;
        }

        std::unreachable();
    }

    VkComponentSwizzle ImageComponentSwizzleToVkComponentSwizzle(const ImageChannelSwizzling componentSwizzle)
    {
        switch (componentSwizzle)
        {
            case ImageChannelSwizzling::Identity:       return VK_COMPONENT_SWIZZLE_IDENTITY;
            case ImageChannelSwizzling::Zero:           return VK_COMPONENT_SWIZZLE_ZERO;
            case ImageChannelSwizzling::One:            return VK_COMPONENT_SWIZZLE_ONE;
            case ImageChannelSwizzling::Red:            return VK_COMPONENT_SWIZZLE_R;
            case ImageChannelSwizzling::Green:          return VK_COMPONENT_SWIZZLE_G;
            case ImageChannelSwizzling::Blue:           return VK_COMPONENT_SWIZZLE_B;
            case ImageChannelSwizzling::Alpha:          return VK_COMPONENT_SWIZZLE_A;
        }

        std::unreachable();
    }

    VmaMemoryUsage ImageMemoryLocationToVmaMemoryUsage(const ImageMemoryLocation memoryLocation)
    {
        switch (memoryLocation)
        {
            case ImageMemoryLocation::Host:      return VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
            case ImageMemoryLocation::Device:      return VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
        }

        std::unreachable();
    }

    /* --- CONSTRUCTORS --- */

    DeviceResult VulkanDevice::CreateImage(const ImageCreateInfo& createInfo, std::unique_ptr<Image>& outImage) const
    {
        if (const DeviceResult result = Device::CreateImage(createInfo, outImage); result != DeviceResult::Success)
            return result;

        std::unique_ptr<VulkanImage> image(new VulkanImage());
        image->name = createInfo.name;
        image->device = this;
        image->dimensions = createInfo.dimensions;
        image->format = createInfo.format;
        image->levelCount = createInfo.levelCount;
        image->layerCount = createInfo.layerCount;
        image->sampling = createInfo.sampling;
        image->type = createInfo.type;
        image->usage = createInfo.usage;

        // Set up image create info
        const VkImageCreateInfo imageCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
            .flags = static_cast<u32>(createInfo.type == ImageType::Cube) * VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT,
            .imageType = ImageTypeToVkImageType(createInfo.type),
            .format = ImageFormatToVkFormat(createInfo.format),
            .extent = {
                .width = createInfo.dimensions.width,
                .height = createInfo.dimensions.height,
                .depth = createInfo.dimensions.depth
            },
            .mipLevels = createInfo.levelCount,
            .arrayLayers = createInfo.layerCount,
            .samples = ImageSamplingToVkSampleCountFlags(createInfo.sampling),
            .tiling = VK_IMAGE_TILING_OPTIMAL,
            .usage = ImageUsageToVkImageUsageFlags(createInfo.usage),
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED
        };

        // Set up image allocation info
        const VmaAllocationCreateInfo allocationCreateInfo
        {
            .usage = ImageMemoryLocationToVmaMemoryUsage(createInfo.memoryLocation),
            .preferredFlags = static_cast<VkMemoryPropertyFlags>((createInfo.usage & ImageUsage::TransientAttachment) != 0 ? VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT : 0),
            .memoryTypeBits = std::numeric_limits<u32>::max(),
            .priority = 0.5f,
        };

        // Create and allocate image
        if (const VkResult result = vmaCreateImage(vmaAllocator, &imageCreateInfo, &allocationCreateInfo, &image->image, &image->allocation, nullptr); result != VK_SUCCESS)
        {
            HandleVulkanResult(result, SR_FORMAT("Could not create image [{0}] on device [{1}]", createInfo.name, GetName()));
            return VkResultToDeviceResult(result);
        }

        // Set up image view create info
        const VkImageViewCreateInfo imageViewCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image = image->image,
            .viewType = ImageTypeToVkImageViewType(createInfo.type, createInfo.layerCount),
            .format = imageCreateInfo.format,
            .components = {
                .r = ImageComponentSwizzleToVkComponentSwizzle(createInfo.swizzling.r),
                .g = ImageComponentSwizzleToVkComponentSwizzle(createInfo.swizzling.g),
                .b = ImageComponentSwizzleToVkComponentSwizzle(createInfo.swizzling.b),
                .a = ImageComponentSwizzleToVkComponentSwizzle(createInfo.swizzling.a)
            },
            .subresourceRange = {
                .aspectMask = image->GetVulkanAspectFlags(),
                .baseMipLevel = 0,
                .levelCount = createInfo.levelCount,
                .baseArrayLayer = 0,
                .layerCount = createInfo.layerCount
            }
        };

        // Create the image view
        if (const VkResult result = functionTable.vkCreateImageView(device, &imageViewCreateInfo, nullptr, &image->imageView); result != VK_SUCCESS)
        {
            HandleVulkanResult(result, SR_FORMAT("Could not create view of image [{0}] on device [{1}]", createInfo.name, GetName()));
            return VkResultToDeviceResult(result);
        }

        // Shaders store to cube images as 2D arrays of their faces (see Sierra.slang), which the type of view they are registered with must match, and storage views cannot be swizzled
        if (createInfo.usage & ImageUsage::Storage && (createInfo.type == ImageType::Cube || createInfo.swizzling != ImageSwizzling { }))
        {
            VkImageViewCreateInfo storageImageViewCreateInfo = imageViewCreateInfo;
            if (createInfo.type == ImageType::Cube) storageImageViewCreateInfo.viewType = VK_IMAGE_VIEW_TYPE_2D_ARRAY;
            storageImageViewCreateInfo.components = { };

            if (const VkResult result = functionTable.vkCreateImageView(device, &storageImageViewCreateInfo, nullptr, &image->storageImageView); result != VK_SUCCESS)
            {
                HandleVulkanResult(result, SR_FORMAT("Could not create storage view of image [{0}] on device [{1}]", createInfo.name, GetName()));
                return VkResultToDeviceResult(result);
            }
        }

        // Set object names
        SetResourceName(image->image, VK_OBJECT_TYPE_IMAGE, createInfo.name);
        SetResourceName(image->imageView, VK_OBJECT_TYPE_IMAGE_VIEW, SR_FORMAT("Image view of image [{0}]", createInfo.name));
        if (image->storageImageView != VK_NULL_HANDLE) SetResourceName(image->storageImageView, VK_OBJECT_TYPE_IMAGE_VIEW, SR_FORMAT("Storage image view of image [{0}]", createInfo.name));

        // Make image accessible from shaders, for whichever of its usages they can access it with
        if (createInfo.usage & (ImageUsage::Sample | ImageUsage::Storage))
        {
            const VkImageView storageImageView = image->storageImageView != VK_NULL_HANDLE ? image->storageImageView : image->imageView;
            image->resourceID = resourceTable.AddImage(createInfo.usage & ImageUsage::Sample ? image->imageView : VK_NULL_HANDLE, createInfo.usage & ImageUsage::Storage ? storageImageView : VK_NULL_HANDLE);
        }

        outImage = std::move(image);
        return DeviceResult::Success;
    }

    VulkanImage::VulkanImage(const VulkanDevice& givenDevice, VkImage givenImage, VkImageView givenImageView, const ImageCreateInfo& createInfo)
        : VulkanResource(createInfo.name), device(&givenDevice), dimensions(createInfo.dimensions), format(createInfo.format), levelCount(createInfo.levelCount), layerCount(createInfo.layerCount), sampling(createInfo.sampling), type(createInfo.type), usage(createInfo.usage), image(givenImage), imageView(givenImageView)
    {

    }

    /* --- DESTRUCTOR --- */

    VulkanImage::~VulkanImage()
    {
        // NOTE: Images are only destroyed once the GPU is done with them (see DestructionScheduler), so their slots can be reused right away
        if (resourceID.has_value()) device->GetResourceTable().RemoveImage(*resourceID);

        if (storageImageView != VK_NULL_HANDLE) device->GetFunctionTable().vkDestroyImageView(device->GetVulkanDevice(), storageImageView, nullptr);
        device->GetFunctionTable().vkDestroyImageView(device->GetVulkanDevice(), imageView, nullptr);
        if (allocation != nullptr) vmaDestroyImage(device->GetVulkanMemoryAllocator(), image, allocation);
    }

}