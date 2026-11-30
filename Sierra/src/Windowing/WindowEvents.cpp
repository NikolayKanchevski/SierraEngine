//
// Created by Nikolay Kanchevski on 22.09.24.
//

#include "WindowEvents.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    WindowResizeEvent::WindowResizeEvent(const Dimensions2D dimensions) noexcept
        : dimensions(dimensions)
    {

    }

    /* --- CONSTRUCTORS --- */

    WindowMoveEvent::WindowMoveEvent(const Vector2Int position) noexcept
        : position(position)
    {

    }

    /* --- CONSTRUCTORS --- */

    WindowFocusEvent::WindowFocusEvent(const bool focused) noexcept
        : focused(focused)
    {

    }

}