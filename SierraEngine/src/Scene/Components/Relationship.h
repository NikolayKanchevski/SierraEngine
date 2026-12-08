//
// Created by Nikolay Kanchevski on 15.05.24.
//

#pragma once

#include "../EntityID.h"

namespace SierraEngine
{

    struct Relationship
    {
        std::optional<EntityID> parent = std::nullopt;
        std::vector<EntityID> children = { };
        bool enabled = true;
    };

}
