//
// Created by Nikolay Kanchevski on 22.09.24.
//

#include "WindowEvents.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    WindowResizeEvent::WindowResizeEvent(const Dimensions2D givenDimensions) noexcept
        : dimensions(givenDimensions)
    {

    }

    /* --- CONSTRUCTORS --- */

    WindowMoveEvent::WindowMoveEvent(const Vector2Int givenPosition) noexcept
        : position(givenPosition)
    {

    }

    /* --- CONSTRUCTORS --- */

    WindowFocusEvent::WindowFocusEvent(const bool givenFocused) noexcept
        : focused(givenFocused)
    {

    }

}