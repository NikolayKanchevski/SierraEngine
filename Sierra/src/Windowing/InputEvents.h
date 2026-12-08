//
// Created by Nikolay Kanchevski on 22.09.24.
//

#pragma once

#include "../Events/Event.h"

#include "Key.h"
#include "MouseButton.h"

namespace Sierra
{

    class SIERRA_API InputEvent : public Event
    {
    protected:
        /* --- CONSTRUCTORS --- */
        InputEvent() = default;

    };

    class SIERRA_API KeyEvent : public InputEvent
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] Key GetKey() const { return key; }

    protected:
        /* --- CONSTRUCTORS --- */
        explicit KeyEvent(Key key);

    private:
        const Key key;

    };

    class SIERRA_API KeyPressEvent final : public KeyEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit KeyPressEvent(Key key);

    };

    class SIERRA_API KeyReleaseEvent final : public KeyEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit KeyReleaseEvent(Key key);

    };

    class SIERRA_API MouseButtonEvent : public InputEvent
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] MouseButton GetMouseButton() const { return mouseButton; }

    protected:
        /* --- CONSTRUCTORS --- */
        explicit MouseButtonEvent(MouseButton mouseButton);

    private:
        const MouseButton mouseButton;

    };

    class SIERRA_API MouseButtonPressEvent final : public MouseButtonEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit MouseButtonPressEvent(MouseButton mouseButton);

    };

    class SIERRA_API MouseButtonReleaseEvent final : public MouseButtonEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit MouseButtonReleaseEvent(MouseButton mouseButton);

    };

    class SIERRA_API MouseScrollEvent final : public InputEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit MouseScrollEvent(f32x2 scroll);

        /* --- GETTER METHODS --- */
        [[nodiscard]] f32 GetHorizontalScroll() const { return scroll.x; }
        [[nodiscard]] f32 GetVerticalScroll() const { return scroll.y; }

    private:
        const f32x2 scroll;

    };

}