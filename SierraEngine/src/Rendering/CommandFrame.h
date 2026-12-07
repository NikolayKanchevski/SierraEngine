//
// Created by Nikolay Kanchevski on 16.11.26.
//

#pragma once

#include <Sierra/src/Rendering/Device.h>

#include "../Core/API.h"

namespace SierraEngine
{

    struct SIERRA_ENGINE_API CommandFrame
    {
        const Sierra::Device& device;
        Sierra::CommandBuffer& commandBuffer;
        Sierra::DestructionScheduler& destructionScheduler;
    };

}
