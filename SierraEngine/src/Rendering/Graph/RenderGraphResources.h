//
// Created by Nikolay Kanchevski on 12.2.26.
//

#pragma once

#include <Sierra/src/Core/Base.h>

#include "../../Core/API.h"

namespace SierraEngine
{
    /* --- TYPE DEFINITIONS --- */
    using RenderGraphResource = u32;

    enum class RenderGraphImage : RenderGraphResource { };
    enum class RenderGraphBuffer : RenderGraphResource { };
    enum class RenderGraphPass : RenderGraphResource { };

}
