//
// Created by Nikolay Kanchevski on 22.12.26.
//

#pragma once

#include <Sierra/Sierra.slang>

namespace Sierra
{

    struct DrawIndirectCommandData
    {
        u32 vertexCount;
        u32 instanceCount;
        u32 firstVertex;
        u32 firstInstance;
    };

    struct DrawIndexedIndirectCommandData
    {
        u32 indexCount;
        u32 instanceCount;
        u32 firstIndex;
        i32 vertexOffset;
        u32 firstInstance;
    };

}