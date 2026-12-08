//
// Created by Nikolay Kanchevski on 28.12.24.
//

#pragma once

#include <SierraEngine/src/Assets/Textures/TextureImporter.h>

namespace SierraEngine
{

    class AutoTextureImporter final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit AutoTextureImporter(const SerializedAssetData& data, Sierra::Stream& blob);

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<TextureID> ImportID() const;
        [[nodiscard]] std::optional<AssetMetadata> ImportMetadata() const;
        [[nodiscard]] std::optional<TextureProperties> ImportProperties() const;
        [[nodiscard]] std::optional<ImportedTexture> Import(const TextureImportInfo& importInfo) const;

    private:
        Sierra::Stream* blob;
        std::unique_ptr<TextureImporter> strategy = nullptr;

    };

}