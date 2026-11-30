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
    public:
        /* --- COPY SEMANTICS --- */
        WindowEvent(const WindowEvent&) = delete;
        WindowEvent& operator=(const WindowEvent&) = delete;

        /* --- DESTRUCTOR --- */
        ~WindowEvent() noexcept override = default;

    protected:
        /* --- CONSTRUCTORS --- */
        WindowEvent() noexcept = default;

        /* --- MOVE SEMANTICS --- */
        WindowEvent(WindowEvent&&) = default;
        WindowEvent& operator=(WindowEvent&&) = default;

    };

    class SIERRA_API WindowResizeEvent final : public WindowEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit WindowResizeEvent(Dimensions2D dimensions) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] Dimensions2D GetDimensions() const noexcept { return dimensions; }
        [[nodiscard]] uint32 GetWidth() const noexcept { return dimensions.width; }
        [[nodiscard]] uint32 GetHeight() const noexcept { return dimensions.height; }

        /* --- COPY SEMANTICS --- */
        WindowResizeEvent(const WindowResizeEvent&) = delete;
        WindowResizeEvent& operator=(const WindowResizeEvent&) = delete;

        /* --- MOVE SEMANTICS --- */
        WindowResizeEvent(WindowResizeEvent&&) = default;
        WindowResizeEvent& operator=(WindowResizeEvent&&) = default;

        /* --- DESTRUCTOR --- */
        ~WindowResizeEvent() noexcept override = default;

    private:
        Dimensions2D dimensions = { };

    };

    class SIERRA_API WindowMoveEvent final : public WindowEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit WindowMoveEvent(Vector2Int position) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] Vector2Int GetPosition() const noexcept { return position; }

        /* --- COPY SEMANTICS --- */
        WindowMoveEvent(const WindowMoveEvent&) = delete;
        WindowMoveEvent& operator=(const WindowMoveEvent&) = delete;

        /* --- MOVE SEMANTICS --- */
        WindowMoveEvent(WindowMoveEvent&&) = default;
        WindowMoveEvent& operator=(WindowMoveEvent&&) = default;

        /* --- DESTRUCTOR --- */
        ~WindowMoveEvent() noexcept override = default;

    private:
        Vector2Int position = { 0, 0 };

    };

    class SIERRA_API WindowFocusEvent final : public WindowEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit WindowFocusEvent(bool focused) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool IsFocused() const noexcept { return focused; }

        /* --- COPY SEMANTICS --- */
        WindowFocusEvent(const WindowFocusEvent&) = delete;
        WindowFocusEvent& operator=(const WindowFocusEvent&) = delete;

        /* --- MOVE SEMANTICS --- */
        WindowFocusEvent(WindowFocusEvent&&) = default;
        WindowFocusEvent& operator=(WindowFocusEvent&&) = default;

        /* --- DESTRUCTOR --- */
        ~WindowFocusEvent() noexcept override = default;

    private:
        bool focused = false;

    };

    class SIERRA_API WindowMinimizeEvent final : public WindowEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        WindowMinimizeEvent() noexcept = default;

        /* --- COPY SEMANTICS --- */
        WindowMinimizeEvent(const WindowMinimizeEvent&) = delete;
        WindowMinimizeEvent& operator=(const WindowMinimizeEvent&) = delete;

        /* --- MOVE SEMANTICS --- */
        WindowMinimizeEvent(WindowMinimizeEvent&&) = default;
        WindowMinimizeEvent& operator=(WindowMinimizeEvent&&) = default;

        /* --- DESTRUCTOR --- */
        ~WindowMinimizeEvent() noexcept override = default;
    };

    class SIERRA_API WindowMaximizeEvent final : public WindowEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        WindowMaximizeEvent() noexcept = default;

        /* --- COPY SEMANTICS --- */
        WindowMaximizeEvent(const WindowMaximizeEvent&) = delete;
        WindowMaximizeEvent& operator=(const WindowMaximizeEvent&) = delete;

        /* --- MOVE SEMANTICS --- */
        WindowMaximizeEvent(WindowMaximizeEvent&&) = default;
        WindowMaximizeEvent& operator=(WindowMaximizeEvent&&) = default;

        /* --- DESTRUCTOR --- */
        ~WindowMaximizeEvent() noexcept override = default;
    };

    class SIERRA_API WindowCloseEvent final : public WindowEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        WindowCloseEvent() noexcept = default;

        /* --- COPY SEMANTICS --- */
        WindowCloseEvent(const WindowCloseEvent&) = delete;
        WindowCloseEvent& operator=(const WindowCloseEvent&) = delete;

        /* --- MOVE SEMANTICS --- */
        WindowCloseEvent(WindowCloseEvent&&) = default;
        WindowCloseEvent& operator=(WindowCloseEvent&&) = default;

        /* --- DESTRUCTOR --- */
        ~WindowCloseEvent() noexcept override = default;
    };

}