//
// Created by Nikolay Kanchevski on 22.09.24.
//

#pragma once

#include "../Events/Event.h"

#include "Touch.h"

namespace Sierra
{

    class SIERRA_API TouchEvent : public Event
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] const Touch& GetTouch() const { return touch; }

    protected:
        /* --- CONSTRUCTORS --- */
        explicit TouchEvent(const Touch& touch);

    private:
        const Touch touch;

    };

    class SIERRA_API TouchPressEvent final : public TouchEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit TouchPressEvent(const Touch& touch);

    };

    class SIERRA_API TouchMoveEvent final : public TouchEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit TouchMoveEvent(const Touch& touch);

    };

    class SIERRA_API TouchReleaseEvent final : public TouchEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit TouchReleaseEvent(const Touch& touch);

    };

}