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
        [[nodiscard]] AssetFormatSignature GetFormatSignature() const noexcept override { return FORMAT_SIGNATURE; }

        /* --- COPY SEMANTICS --- */
        YAMLImporter(const YAMLImporter&) = delete;
        YAMLImporter& operator=(const YAMLImporter&) = delete;

        /* --- DESTRUCTOR --- */
        ~YAMLImporter() noexcept override = default;

    protected:
        /* --- CONSTRUCTORS --- */
        YAMLImporter() noexcept = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<AssetID> ImportID(ryml::ConstNodeRef rootNode) const noexcept;
        [[nodiscard]] std::optional<AssetMetadata> ImportMetadata(ryml::ConstNodeRef rootNode) const noexcept;

        /* --- MOVE SEMANTICS --- */
        YAMLImporter(YAMLImporter&&) noexcept = default;
        YAMLImporter& operator=(YAMLImporter&&) noexcept = default;

    };

}
