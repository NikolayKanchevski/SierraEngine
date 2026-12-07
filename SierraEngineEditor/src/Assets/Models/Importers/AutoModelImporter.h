//
// Created by Nikolay Kanchevski on 11.24.26.
//

#pragma once

#include <SierraEngine/src/Assets/Models/ModelImporter.h>

namespace SierraEngine
{

    class AutoModelImporter final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit AutoModelImporter(const SerializedAssetData& data, Sierra::Stream& blob) noexcept;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<ModelID> ImportID() const noexcept;
        [[nodiscard]] std::optional<AssetMetadata> ImportMetadata() const noexcept;
        [[nodiscard]] std::optional<ImportedModel> Import() const noexcept;

        /* --- COPY SEMANTICS --- */
        AutoModelImporter(const AutoModelImporter&) = delete;
        AutoModelImporter& operator=(const AutoModelImporter&) = delete;

        /* --- MOVE SEMANTICS --- */
        AutoModelImporter(AutoModelImporter&&) noexcept = default;
        AutoModelImporter& operator=(AutoModelImporter&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~AutoModelImporter() noexcept = default;

    private:
        Sierra::Stream* blob;
        std::unique_ptr<ModelImporter> strategy = nullptr;

    };

}
