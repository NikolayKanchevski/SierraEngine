//
// Created by Nikolay Kanchevski on 30.11.26.
//

#pragma once

#include "../AssetImporter.h"
#include "SceneSerializer.h"

namespace SierraEngine
{

    struct ImportedScene
    {
        SceneID ID = { };
        AssetHeader header = { };
        AssetMetadata metadata = { };
        Scene scene;
    };

    class SIERRA_ENGINE_API SceneImporter : public virtual AssetImporter
    {
    public:
        /* --- CONSTANTS --- */
        constexpr static AssetTypeSignature TYPE_SIGNATURE = { 'S', 'C' };

        /* --- POLLING METHODS --- */
        [[nodiscard]] virtual std::optional<SceneID> ImportID() const = 0;
        [[nodiscard]] virtual std::optional<AssetMetadata> ImportMetadata() const = 0;
        [[nodiscard]] virtual std::optional<ImportedScene> Import(Sierra::Stream& blob) const = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetTypeSignature GetTypeSignature() const noexcept override { return TYPE_SIGNATURE; }

        /* --- COPY SEMANTICS --- */
        SceneImporter(const SceneImporter&) = delete;
        SceneImporter& operator=(const SceneImporter&) = delete;

        /* --- DESTRUCTOR --- */
        ~SceneImporter() noexcept override = default;

    protected:
        /* --- CONSTRUCTORS --- */
        SceneImporter() noexcept = default;

        /* --- MOVE SEMANTICS --- */
        SceneImporter(SceneImporter&&) noexcept = default;
        SceneImporter& operator=(SceneImporter&&) noexcept = default;

    };

}
