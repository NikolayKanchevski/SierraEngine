//
// Created by Nikolay Kanchevski on 11.11.24.
//

#pragma once

#include <SierraEngine/src/Assets/Models/ModelLoader.h>

namespace SierraEngine
{

    namespace AutoModelLoader
    {
        [[nodiscard]] std::optional<LoadedModel> Load(const ModelLoadInfo& loadInfo) noexcept;
    }

}