//
// Created by Nikolay Kanchevski on 25.09.24.
//

#include "SwapchainEvents.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    SwapchainResizeEvent::SwapchainResizeEvent(const Dimensions2D givenDimensions, const f32 givenScaling)
        : dimensions(givenDimensions), scaling(givenScaling)
    {

    }

}