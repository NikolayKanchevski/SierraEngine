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
        [[nodiscard]] ImageSampling GetSampling() const override;

        [[nodiscard]] std::optional<SampledImageID> GetSampledID() const override { return sampledImageID; }
        [[nodiscard]] std::optional<StorageImageID> GetStorageID() const override { return storageImageID; }

        [[nodiscard]] id<MTLTexture> GetMetalTexture() const { return texture; }

        /* --- DESTRUCTOR --- */
        ~MetalImage() override;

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

        std::optional<SampledImageID> sampledImageID = std::nullopt;
        std::optional<StorageImageID> storageImageID = std::nullopt;

    };

}
