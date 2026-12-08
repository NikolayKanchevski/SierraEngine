//
// Created by Nikolay Kanchevski on 8.11.24.
//

#pragma once

#include <Sierra/src/Core/Base.h>

namespace SierraEngine
{

    struct MeshView
    {
        u32 vertexOffset = 0;
        u32 vertexCount = 0;

        u32 indexOffset = 0;
        u32 indexCount = 0;
    };

}