//
// Created by Nikolay Kanchevski on 22.04.24.
//

#pragma once

#include <Sierra/src/Core/Base.h>

namespace SierraEngine
{

    struct Vertex
    {
        Vector3 position = { 0.0f, 0.0f, 0.0f };
        Vector3 normal = { 0.0f, 0.0f, 0.0f };
        Vector2 UV = { 0.0f, 0.0f };
    };

}
