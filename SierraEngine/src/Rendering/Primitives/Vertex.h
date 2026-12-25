//
// Created by Nikolay Kanchevski on 22.04.24.
//

#pragma once

#include <Sierra/src/Core/Base.h>

namespace SierraEngine
{

    struct Vertex
    {
        f32x3 position = { 0.0f, 0.0f, 0.0f };
        f32x3 normal = { 0.0f, 0.0f, 0.0f };
        f32x2 UV = { 0.0f, 0.0f };
        f32x4 tangent = { 0.0f, 0.0f, 0.0f, 0.0f };
    };

}
