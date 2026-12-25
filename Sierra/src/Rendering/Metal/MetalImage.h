//
// Created by Nikolay Kanchevski on 7.12.23.
//

#pragma once

#if !defined(__OBJC__)
    namespace Sierra
    {
        using MTLTexture = void;
        using MTLTextureType = unsigned long;
        using MTLPixelFormat = unsigned long;
        using MTLTextureUsage = unsigned long;
        using NSUInteger = unsigned long;
        using MTLStorageMode = unsigned long;
        using MTLCPUCacheMode = unsigned long;
    }
#endif

#include "../Image.h"
#include "MetalResource.h"

#include "MetalDevice.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API MTLTextureType ImageSettingsToTextureType(ImageType type, u32 layerCount, ImageSampling sampling);
    [[nodiscard]] SIERRA_API MTLPixelFormat ImageFormatToPixelFormat(ImageFormat format);
    [[nodiscard]] SIERRA_API MTLTextureUsage ImageUsageToTextureUsage(ImageUsage usage);
    [[nodiscard]] SIERRA_API NSUInteger ImageSamplingToUInteger(ImageSampling sampling);
    [[nodiscard]] SIERRA_API MTLTextureSwizzleChannels ImageSwizzlingToTextureSwizzleChannels(ImageSwizzling swizzling);
    [[nodiscard]] SIERRA_API MTLStorageMode ImageMemoryLocationToStorageMode(ImageMemoryLocation memoryLocation);
    [[nodiscard]] SIERRA_API MTLCPUCacheMode ImageMemoryLocationToCPUCacheMode(ImageMemoryLocation memoryLocation);

    class SIERRA_API MetalImage final : public Image, public MetalResource
    {
    public:
        /* --- CONSTRUCTORS --- */
        MetalImage(const MetalDevice& device, id<MTLTexture> texture, const ImageCreateInfo& createInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::string_view GetName() const override;

        [[nodiscard]] Dimensions3D GetDimensions() const override;
        [[nodiscard]] ImageFormat GetFormat() const override;

        [[nodiscard]] u32 GetLevelCount() const override;
        [[nodiscard]] u32 GetLayerCount() const override;

        [[nodiscard]] ImageType GetType() const override { return type; }
        [[nodiscard]] ImageUsage GetUsage() const override { return usage; }
        [[nodiscard]] ImageSampling GetSampling() const override;

        [[nodiscard]] id<MTLTexture> GetMetalTexture() const { return texture; }

        /* --- DESTRUCTOR --- */
        ~MetalImage() override;

    protected:
        /* --- GETTER METHODS --- */
        [[nodiscard]] std::optional<ImageID> GetResourceID() const override { return resourceID; }

    private:
        friend class MetalDevice;
        friend class MetalSwapchain;

        /* --- CONSTRUCTORS --- */
        MetalImage() = default;

        /* --- PROPERTIES --- */
        const MetalDevice* device = nullptr;

        id<MTLTexture> texture = nil;
        id<MTLTexture> storageTexture = nil;
        ImageFormat format = ImageFormat::Undefined;
        ImageType type = ImageType::Plane;
        ImageUsage usage = ImageUsage::Undefined;

        std::optional<ImageID> resourceID = std::nullopt;

    };

}
