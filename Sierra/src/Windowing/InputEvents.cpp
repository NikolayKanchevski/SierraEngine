//
// Created by Nikolay Kanchevski on 22.09.24.
//

#include "InputEvents.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    KeyEvent::KeyEvent(const Key givenKey)
        : key(givenKey)
    {

    }

    /* --- CONSTRUCTORS --- */

    KeyPressEvent::KeyPressEvent(const Key givenKey)
        : KeyEvent(givenKey)
    {

    }

    /* --- CONSTRUCTORS --- */

    KeyReleaseEvent::KeyReleaseEvent(const Key givenKey)
        : KeyEvent(givenKey)
    {

    }

    /* --- CONSTRUCTORS --- */

    MouseButtonEvent::MouseButtonEvent(const MouseButton givenMouseButton)
        : mouseButton(givenMouseButton)
    {

    }

    /* --- CONSTRUCTORS --- */

    MouseButtonPressEvent::MouseButtonPressEvent(const MouseButton givenMouseButton)
        : MouseButtonEvent(givenMouseButton)
    {

    }

    /* --- CONSTRUCTORS --- */

    MouseButtonReleaseEvent::MouseButtonReleaseEvent(const MouseButton givenMouseButton)
        : MouseButtonEvent(givenMouseButton)
    {

    }

    /* --- CONSTRUCTORS --- */

    MouseScrollEvent::MouseScrollEvent(const f32x2 givenScroll)
        : scroll(givenScroll)
    {

    }

}