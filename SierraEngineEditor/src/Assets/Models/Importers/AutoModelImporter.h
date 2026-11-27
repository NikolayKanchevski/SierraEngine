//
// Created by Nikolay Kanchevski on 11.24.26.
//

#pragma once

namespace SierraEngine
{

    namespace AutoModelImporter
    {
        [[nodiscard]] std::optional<ImportedModel> Import(const ModelImportInfo& importInfo);
    }

}