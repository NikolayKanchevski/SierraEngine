//
// Created by Nikolay Kanchevski on 22.09.24.
//

#include "WindowEvents.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    WindowResizeEvent::WindowResizeEvent(const Dimensions2D givenDimensions)
        : dimensions(givenDimensions)
    {

    }

    /* --- CONSTRUCTORS --- */

    WindowMoveEvent::WindowMoveEvent(const i32x2 givenPosition)
        : position(givenPosition)
    {

    }

    /* --- CONSTRUCTORS --- */

    WindowFocusEvent::WindowFocusEvent(const bool givenFocused)
        : focused(givenFocused)
    {

    }

}