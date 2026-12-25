//
// Created by Nikolay Kanchevski on 30.11.26.
//

#pragma once

#include "../AssetImporter.h"
#include "SceneSerializer.h"
#include "../../Rendering/Objects/ArenaAllocator.h"

namespace SierraEngine
{

    struct SceneImportInfo
    {
        ArenaAllocator& arenaAllocator;
    };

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
        [[nodiscard]] virtual std::optional<ImportedScene> Import(Sierra::Stream& blob, const SceneImportInfo& importInfo) const = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetTypeSignature GetTypeSignature() const override { return TYPE_SIGNATURE; }

    protected:
        /* --- CONSTRUCTORS --- */
        SceneImporter() = default;

    };

}
