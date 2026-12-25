//
// Created by Nikolay Kanchevski on 22.04.24.
//

#pragma once

#include "../../Assets/AssetID.h"

namespace SierraEngine
{

    struct MeshRenderer final : Component
    {
        MeshID mesh = { };
        std::optional<MaterialID> material = std::nullopt;
    };

}
