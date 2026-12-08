//
// Created by Nikolay Kanchevski on 22.09.24.
//

#pragma once

#include "../Events/Event.h"

namespace Sierra
{

    class SIERRA_API CursorEvent : public Event
    {
    protected:
        /* --- CONSTRUCTORS --- */
        CursorEvent() = default;

    };

    class SIERRA_API CursorMoveEvent final : public CursorEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit CursorMoveEvent(i32x2 position);

        /* --- GETTER METHODS --- */
        [[nodiscard]] i32x2 GetPosition() const { return position; }

    private:
        const i32x2 position;

    };

}