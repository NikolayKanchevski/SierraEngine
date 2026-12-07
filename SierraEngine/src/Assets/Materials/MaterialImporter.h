//
// Created by Nikolay Kanchevski on 22.11.24.
//

#pragma once

#include "../AssetImporter.h"

#include "MaterialSerializer.h"

namespace SierraEngine
{

    struct ImportedMaterial
    {
        MaterialID ID = { };
        AssetHeader header = { };
        AssetMetadata metadata = { };

        MaterialSettings settings = { };
    };

    class SIERRA_ENGINE_API MaterialImporter : public virtual AssetImporter
    {
    public:
        /* --- CONSTANTS METHODS --- */
        constexpr static AssetTypeSignature TYPE_SIGNATURE = { 'M', 'T' };

        /* --- POLLING METHODS --- */
        [[nodiscard]] virtual std::optional<MaterialID> ImportID() const = 0;
        [[nodiscard]] virtual std::optional<AssetMetadata> ImportMetadata() const = 0;
        [[nodiscard]] virtual std::optional<ImportedMaterial> Import(Sierra::Stream& blob) const = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetTypeSignature GetTypeSignature() const noexcept override { return TYPE_SIGNATURE; }

        /* --- COPY SEMANTICS --- */
        MaterialImporter(const MaterialImporter&) = delete;
        MaterialImporter& operator=(const MaterialImporter&) = delete;

        /* --- DESTRUCTOR --- */
        ~MaterialImporter() noexcept override = default;

    protected:
        /* --- CONSTRUCTORS --- */
        MaterialImporter() noexcept = default;

        /* --- MOVE SEMANTICS --- */
        MaterialImporter(MaterialImporter&&) noexcept = default;
        MaterialImporter& operator=(MaterialImporter&&) noexcept = default;

    };

}