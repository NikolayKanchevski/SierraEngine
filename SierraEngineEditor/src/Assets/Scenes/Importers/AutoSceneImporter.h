//
// Created by Nikolay Kanchevski on 30.11.26.
//

#pragma once

namespace SierraEngine
{

    namespace AutoSceneImporter
    {
        [[nodiscard]] std::optional<ImportedScene> Import(const SceneImportInfo& importInfo) noexcept;
    };

}
