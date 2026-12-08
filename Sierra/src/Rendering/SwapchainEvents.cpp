//
// Created by Nikolay Kanchevski on 25.09.24.
//

#include "SwapchainEvents.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    SwapchainResizeEvent::SwapchainResizeEvent(const Dimensions2D givenDimensions, const float32 givenScaling) noexcept
        : dimensions(givenDimensions), scaling(givenScaling)
    {

    }

}