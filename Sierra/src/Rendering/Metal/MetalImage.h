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
    [[nodiscard]] SIERRA_API MTLTextureType ImageSettingsToTextureType(ImageType type, u32 layerCount, ImageSampling sampling) noexcept;
    [[nodiscard]] SIERRA_API MTLPixelFormat ImageFormatToPixelFormat(ImageFormat format) noexcept;
    [[nodiscard]] SIERRA_API MTLTextureUsage ImageUsageToTextureUsage(ImageUsage usage) noexcept;
    [[nodiscard]] SIERRA_API NSUInteger ImageSamplingToUInteger(ImageSampling sampling) noexcept;
    [[nodiscard]] SIERRA_API MTLTextureSwizzleChannels ImageSwizzlingToTextureSwizzleChannels(ImageSwizzling swizzling) noexcept;
    [[nodiscard]] SIERRA_API MTLStorageMode ImageMemoryLocationToStorageMode(ImageMemoryLocation memoryLocation) noexcept;
    [[nodiscard]] SIERRA_API MTLCPUCacheMode ImageMemoryLocationToCPUCacheMode(ImageMemoryLocation memoryLocation) noexcept;

    class SIERRA_API MetalImage final : public Image, public MetalResource
    {
    public:
        /* --- CONSTRUCTORS --- */
        MetalImage(const MetalDevice& device, const ImageCreateInfo& createInfo);
        MetalImage(const MetalDevice& device, id<MTLTexture> texture, const ImageCreateInfo& createInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::string_view GetName() const noexcept override;

        [[nodiscard]] Dimensions3D GetDimensions() const noexcept override;
        [[nodiscard]] ImageFormat GetFormat() const noexcept override;

        [[nodiscard]] u32 GetLevelCount() const noexcept override;
        [[nodiscard]] u32 GetLayerCount() const noexcept override;
        [[nodiscard]] ImageSampling GetSampling() const noexcept override;

        [[nodiscard]] std::optional<SampledImageID> GetSampledID() const noexcept override { return sampledImageID; }
        [[nodiscard]] std::optional<StorageImageID> GetStorageID() const noexcept override { return storageImageID; }

        [[nodiscard]] id<MTLTexture> GetMetalTexture() const noexcept { return texture; }

        /* --- COPY SEMANTICS --- */
        MetalImage(const MetalImage&) = delete;
        MetalImage& operator=(const MetalImage&) = delete;

        /* --- MOVE SEMANTICS --- */
        MetalImage(MetalImage&&) noexcept = default;
        MetalImage& operator=(MetalImage&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~MetalImage() noexcept override;

    private:
        friend class MetalSwapchain;
        const MetalDevice* device = nullptr;

        id<MTLTexture> texture = nil;
        ImageFormat format = ImageFormat::Undefined;

        std::optional<SampledImageID> sampledImageID = std::nullopt;
        std::optional<StorageImageID> storageImageID = std::nullopt;

    };

}
