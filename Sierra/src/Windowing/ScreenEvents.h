//
// Created by Nikolay Kanchevski on 22.09.24.
//

#pragma once

#include "../Events/Event.h"

#include "ScreenOrientation.h"

namespace Sierra
{

    class SIERRA_API ScreenEvent : public Event
    {
    protected:
        /* --- CONSTRUCTORS --- */
        ScreenEvent() = default;

    };

    class SIERRA_API ScreenReorientEvent final : public ScreenEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit ScreenReorientEvent(ScreenOrientation orientation);

        /* --- GETTER METHODS --- */
        [[nodiscard]] ScreenOrientation GetOrientation() const { return orientation; }

    private:
        const ScreenOrientation orientation;

    };

}