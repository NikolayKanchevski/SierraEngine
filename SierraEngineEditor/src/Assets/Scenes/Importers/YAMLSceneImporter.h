//
// Created by Nikolay Kanchevski on 30.11.26.
//

#pragma once

#include "../../Importers/YAMLImporter.h"

namespace SierraEngine
{

    class YAMLSceneImporter final : public SceneImporter, public YAMLImporter
    {
    public:
        /* --- CONSTRUCTORS --- */
        YAMLSceneImporter() noexcept = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<ImportedScene> Import(const SceneImportInfo& importInfo) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetSignature GetSignature() const noexcept override { return { 'Y', 'A', 'S', 'C' }; }
        [[nodiscard]] AssetVersion GetVersion() const noexcept override { return AssetVersion({ 1, 0, 0 }); }

        /* --- COPY SEMANTICS --- */
        YAMLSceneImporter(const YAMLSceneImporter&) = delete;
        YAMLSceneImporter& operator=(const YAMLSceneImporter&) = delete;

        /* --- MOVE SEMANTICS --- */
        YAMLSceneImporter(YAMLSceneImporter&&) noexcept = default;
        YAMLSceneImporter& operator=(YAMLSceneImporter&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~YAMLSceneImporter() noexcept override = default;

    };

}
