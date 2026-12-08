//
// Created by Nikolay Kanchevski on 6.12.26.
//

#pragma once

#include <SierraEngine/src/Assets/Meshes/MeshImporter.h>

namespace SierraEngine
{

    class AutoMeshImporter final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit AutoMeshImporter(const SerializedAssetData& data, Sierra::Stream& blob);

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<MeshID> ImportID() const;
        [[nodiscard]] std::optional<AssetMetadata> ImportMetadata() const;
        [[nodiscard]] std::optional<ImportedMesh> Import() const;

    private:
        Sierra::Stream* blob;
        std::unique_ptr<MeshImporter> strategy = nullptr;

    };

}
