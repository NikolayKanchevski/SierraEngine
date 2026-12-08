//
// Created by Nikolay Kanchevski on 22.09.24.
//

#include "InputEvents.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    KeyEvent::KeyEvent(const Key givenKey) noexcept
        : key(givenKey)
    {

    }

    /* --- CONSTRUCTORS --- */

    KeyPressEvent::KeyPressEvent(const Key givenKey) noexcept
        : KeyEvent(givenKey)
    {

    }

    /* --- CONSTRUCTORS --- */

    KeyReleaseEvent::KeyReleaseEvent(const Key givenKey) noexcept
        : KeyEvent(givenKey)
    {

    }

    /* --- CONSTRUCTORS --- */

    MouseButtonEvent::MouseButtonEvent(const MouseButton givenMouseButton) noexcept
        : mouseButton(givenMouseButton)
    {

    }

    /* --- CONSTRUCTORS --- */

    MouseButtonPressEvent::MouseButtonPressEvent(const MouseButton givenMouseButton) noexcept
        : MouseButtonEvent(givenMouseButton)
    {

    }

    /* --- CONSTRUCTORS --- */

    MouseButtonReleaseEvent::MouseButtonReleaseEvent(const MouseButton givenMouseButton) noexcept
        : MouseButtonEvent(givenMouseButton)
    {

    }

    /* --- CONSTRUCTORS --- */

    MouseScrollEvent::MouseScrollEvent(const Vector2 givenScroll) noexcept
        : scroll(givenScroll)
    {

    }

}