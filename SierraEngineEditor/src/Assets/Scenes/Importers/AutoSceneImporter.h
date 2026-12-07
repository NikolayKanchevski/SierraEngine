//
// Created by Nikolay Kanchevski on 30.11.26.
//

#pragma once

#include <SierraEngine/src/Assets/Scenes/SceneImporter.h>

namespace SierraEngine
{

    class AutoSceneImporter final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit AutoSceneImporter(const SerializedAssetData& data, Sierra::Stream& blob) noexcept;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<SceneID> ImportID() const noexcept;
        [[nodiscard]] std::optional<AssetMetadata> ImportMetadata() const noexcept;
        [[nodiscard]] std::optional<ImportedScene> Import() const noexcept;

        /* --- COPY SEMANTICS --- */
        AutoSceneImporter(const AutoSceneImporter&) = delete;
        AutoSceneImporter& operator=(const AutoSceneImporter&) = delete;

        /* --- MOVE SEMANTICS --- */
        AutoSceneImporter(AutoSceneImporter&&) noexcept = default;
        AutoSceneImporter& operator=(AutoSceneImporter&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~AutoSceneImporter() noexcept = default;

    private:
        Sierra::Stream* blob;
        std::unique_ptr<SceneImporter> strategy = nullptr;

    };

}
