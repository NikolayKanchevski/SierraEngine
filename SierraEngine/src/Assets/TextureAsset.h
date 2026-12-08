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
        std::span<const u8> buffer = { };
    };

    class SIERRA_ENGINE_API TextureAsset final : public Asset
    {
    public:
        /* --- CONSTANTS --- */
        constexpr static Sierra::ImageUsage IMAGE_USAGE = Sierra::ImageUsage::DestinationMemory | Sierra::ImageUsage::Sample | Sierra::ImageUsage::Filter;

        /* --- CONSTRUCTORS --- */
        explicit TextureAsset(const TextureAssetCreateInfo& createInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] auto& GetSettings(this auto& self) { return self.settings; }

        [[nodiscard]] const Sierra::Image& GetImage() const { return *image; };
        [[nodiscard]] std::optional<Sierra::SampledImageID> GetImageID() const { return image->GetSampledID(); }

        [[nodiscard]] AssetType GetType() const override { return AssetType::Texture; }

    private:
        TextureSettings settings = { };
        std::unique_ptr<Sierra::Image> image = nullptr;
    };

}
