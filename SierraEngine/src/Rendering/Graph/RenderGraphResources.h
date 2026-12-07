//
// Created by Nikolay Kanchevski on 12.2.26.
//

#pragma once

#include <Sierra/src/Core/Handle.hpp>

namespace SierraEngine
{

    using RenderGraphImage = Sierra::Handle<uint32, struct RenderGraphImageTag>;
    using RenderGraphPass = Sierra::Handle<uint32, struct RenderGraphPassTag>;

}
