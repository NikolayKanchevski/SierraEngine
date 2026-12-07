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
        explicit AutoMeshImporter(const SerializedAssetData& data, Sierra::Stream& blob) noexcept;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<MeshID> ImportID() const noexcept;
        [[nodiscard]] std::optional<AssetMetadata> ImportMetadata() const noexcept;
        [[nodiscard]] std::optional<ImportedMesh> Import() const noexcept;

        /* --- COPY SEMANTICS --- */
        AutoMeshImporter(const AutoMeshImporter&) = delete;
        AutoMeshImporter& operator=(const AutoMeshImporter&) = delete;

        /* --- MOVE SEMANTICS --- */
        AutoMeshImporter(AutoMeshImporter&&) noexcept = default;
        AutoMeshImporter& operator=(AutoMeshImporter&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~AutoMeshImporter() noexcept = default;

    private:
        Sierra::Stream* blob;
        std::unique_ptr<MeshImporter> strategy = nullptr;

    };

}
