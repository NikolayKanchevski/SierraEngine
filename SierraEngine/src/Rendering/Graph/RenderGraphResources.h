//
// Created by Nikolay Kanchevski on 12.2.26.
//

#pragma once

#include <Sierra/src/Core/Handle.hpp>

namespace SierraEngine
{

    using RenderGraphImage = Sierra::Handle<u32, struct RenderGraphImageTag>;
    using RenderGraphPass = Sierra::Handle<u32, struct RenderGraphPassTag>;

}
