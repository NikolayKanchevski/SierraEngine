//
// Created by Nikolay Kanchevski on 28.12.24.
//

#pragma once

#include <SierraEngine/src/Assets/Materials/MaterialImporter.h>

namespace SierraEngine
{

    class AutoMaterialImporter final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit AutoMaterialImporter(const SerializedAssetData& data, Sierra::Stream& blob) noexcept;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<MaterialID> ImportID() const noexcept;
        [[nodiscard]] std::optional<AssetMetadata> ImportMetadata() const noexcept;
        [[nodiscard]] std::optional<ImportedMaterial> Import() const noexcept;

        /* --- COPY SEMANTICS --- */
        AutoMaterialImporter(const AutoMaterialImporter&) = delete;
        AutoMaterialImporter& operator=(const AutoMaterialImporter&) = delete;

        /* --- MOVE SEMANTICS --- */
        AutoMaterialImporter(AutoMaterialImporter&&) noexcept = default;
        AutoMaterialImporter& operator=(AutoMaterialImporter&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~AutoMaterialImporter() noexcept = default;

    private:
        Sierra::Stream* blob;
        std::unique_ptr<MaterialImporter> strategy = nullptr;

    };

}
