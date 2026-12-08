//
// Created by Nikolay Kanchevski on 8.11.24.
//

#pragma once

#include <SierraEngine/src/Assets/Models/ModelLoader.h>

namespace SierraEngine
{

    class glTFModelLoader final : public ModelLoader
    {
    public:
        /* --- CONSTRUCTORS --- */
        glTFModelLoader() = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<LoadedModel> Load(const ModelLoadInfo& loadInfo) const override;

    };

}