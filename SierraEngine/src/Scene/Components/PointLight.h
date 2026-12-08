//
// Created by Nikolay Kanchevski on 25.11.26.
//

#pragma once

#include <Sierra/src/Core/Base.h>

namespace SierraEngine
{

    struct PointLight
    {
        f32x3 color = { 1.0f, 1.0f, 1.0f };
        f32 intensity = 1.0f;
        f32 radius = 10.0f;
        bool enabled = true;
    };

}
