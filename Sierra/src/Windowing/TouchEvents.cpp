//
// Created by Nikolay Kanchevski on 22.09.24.
//

#include "TouchEvents.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    TouchEvent::TouchEvent(const Touch& givenTouch)
        : touch(givenTouch)
    {

    }

    /* --- CONSTRUCTORS --- */

    TouchPressEvent::TouchPressEvent(const Touch& givenTouch)
        : TouchEvent(givenTouch)
    {

    }

    /* --- CONSTRUCTORS --- */

    TouchMoveEvent::TouchMoveEvent(const Touch& givenTouch)
        : TouchEvent(givenTouch)
    {

    }

    /* --- CONSTRUCTORS --- */

    TouchReleaseEvent::TouchReleaseEvent(const Touch& givenTouch)
        : TouchEvent(givenTouch)
    {

    }

}