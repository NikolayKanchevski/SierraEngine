//
// Created by Nikolay Kanchevski on 25.09.24.
//

#include "SwapchainEvents.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    SwapchainResizeEvent::SwapchainResizeEvent(const Dimensions2D dimensions, const float32 scaling) noexcept
        : dimensions(dimensions), scaling(scaling)
    {

    }

}