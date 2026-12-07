//
// Created by Nikolay Kanchevski on 12.4.26.
//

#pragma once

#include <Sierra/src/Rendering/Image.h>
#include <Sierra/src/Rendering/Device.h>

#include "Asset.h"
#include "Textures/TextureImporter.h"

namespace SierraEngine
{

    struct TextureAssetCreateInfo
    {
        const Sierra::Device& device;
        Sierra::CommandBuffer& commandBuffer;
        Sierra::DestructionScheduler& destructionScheduler;

        std::string_view name = "Texture";
        TextureSettings settings = { };

        const TextureProperties& properties = { };
        std::span<const uint8> buffer = { };
    };

    class SIERRA_ENGINE_API TextureAsset final : public Asset
    {
    public:
        /* --- CONSTANTS --- */
        constexpr static Sierra::ImageUsage IMAGE_USAGE = Sierra::ImageUsage::DestinationMemory | Sierra::ImageUsage::Sample | Sierra::ImageUsage::Filter;

        /* --- CONSTRUCTORS --- */
        explicit TextureAsset(const TextureAssetCreateInfo& createInfo) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] TextureSettings& GetSettings() noexcept { return settings; }
        [[nodiscard]] const TextureSettings& GetSettings() const noexcept { return settings; }

        [[nodiscard]] const Sierra::Image& GetImage() const noexcept { return *image; };
        [[nodiscard]] std::optional<Sierra::SampledImageID> GetImageID() const noexcept { return image->GetSampledID(); }

        [[nodiscard]] AssetType GetType() const noexcept override { return AssetType::Texture; }

        /* --- COPY SEMANTICS --- */
        TextureAsset(const TextureAsset&) = delete;
        TextureAsset& operator=(const TextureAsset&) = delete;

        /* --- MOVE SEMANTICS --- */
        TextureAsset(TextureAsset&&) noexcept = default;
        TextureAsset& operator=(TextureAsset&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~TextureAsset() noexcept override = default;

    private:
        TextureSettings settings = { };
        std::unique_ptr<Sierra::Image> image = nullptr;
    };

}
