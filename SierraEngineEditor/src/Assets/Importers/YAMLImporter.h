//
// Created by Nikolay Kanchevski on 25.07.24.
//

#pragma once

#include <ryml.hpp>

#include <SierraEngine/src/Assets/AssetID.h>
#include <SierraEngine/src/Assets/AssetImporter.h>
#include <SierraEngine/src/Assets/AssetMetadata.h>

namespace SierraEngine
{

    class YAMLImporter : public virtual AssetImporter
    {
    public:
        /* --- CONSTANTS --- */
        constexpr static AssetFormatSignature FORMAT_SIGNATURE = { 'Y', 'A' };

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetFormatSignature GetFormatSignature() const override { return FORMAT_SIGNATURE; }

    protected:
        /* --- CONSTRUCTORS --- */
        YAMLImporter() = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<AssetID> ImportID(ryml::ConstNodeRef rootNode) const;
        [[nodiscard]] std::optional<AssetMetadata> ImportMetadata(ryml::ConstNodeRef rootNode) const;

    };

}
