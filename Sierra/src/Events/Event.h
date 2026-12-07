//
// Created by Nikolay Kanchevski on 22.09.24.
//

#pragma once

#include "../Core/Base.h"

namespace Sierra
{

    class SIERRA_API Event
    {
    public:
        /* --- COPY SEMANTICS --- */
        Event(const Event&) = delete;
        Event& operator=(const Event&) = delete;

        /* --- DESTRUCTOR --- */
        virtual ~Event() noexcept = default;

    protected:
        /* --- CONSTRUCTORS --- */
        Event() noexcept = default;

        /* --- MOVE SEMANTICS --- */
        Event(Event&&) = default;
        Event& operator=(Event&&) = default;

    };

}