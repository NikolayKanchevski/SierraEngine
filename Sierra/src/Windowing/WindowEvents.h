//
// Created by Nikolay Kanchevski on 22.09.24.
//

#pragma once

#include "../Events/Event.h"
#include "../Utilities/Dimensions.h"

namespace Sierra
{

    class SIERRA_API WindowEvent : public Event
    {
    protected:
        /* --- CONSTRUCTORS --- */
        WindowEvent() = default;

    };

    class SIERRA_API WindowResizeEvent final : public WindowEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit WindowResizeEvent(Dimensions2D dimensions);

        /* --- GETTER METHODS --- */
        [[nodiscard]] Dimensions2D GetDimensions() const { return dimensions; }
        [[nodiscard]] u32 GetWidth() const { return dimensions.width; }
        [[nodiscard]] u32 GetHeight() const { return dimensions.height; }

    private:
        Dimensions2D dimensions = { };

    };

    class SIERRA_API WindowMoveEvent final : public WindowEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit WindowMoveEvent(i32x2 position);

        /* --- GETTER METHODS --- */
        [[nodiscard]] i32x2 GetPosition() const { return position; }

    private:
        i32x2 position = { 0, 0 };

    };

    class SIERRA_API WindowFocusEvent final : public WindowEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit WindowFocusEvent(bool focused);

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool IsFocused() const { return focused; }

    private:
        bool focused = false;

    };

    class SIERRA_API WindowMinimizeEvent final : public WindowEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        WindowMinimizeEvent() = default;

    };

    class SIERRA_API WindowMaximizeEvent final : public WindowEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        WindowMaximizeEvent() = default;

    };

    class SIERRA_API WindowCloseEvent final : public WindowEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        WindowCloseEvent() = default;

    };

}