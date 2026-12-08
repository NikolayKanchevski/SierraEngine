//
// Created by Nikolay Kanchevski on 28.10.23.
//

#pragma once

#include "../../../Core/Base.h"

#if !SR_PLATFORM_LINUX
    #error "Including the X11CursorManager.h file is only allowed in Linux builds!"
#endif

#include "../../CursorManager.h"

#include "X11Context.h"

namespace Sierra
{

    class SIERRA_API X11CursorManager final : public CursorManager
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit X11CursorManager(const X11Context& x11Context, XID window, u32x2 windowSize);

        /* --- POLLING METHODS --- */
        void RegisterCursorMove(i32x2 position) override;

        /* --- SETTER METHODS --- */
        void SetCursorVisibility(bool visible) override;
        void SetCursorPosition(i32x2 position) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool IsCursorVisible() const noexcept override;
        [[nodiscard]] i32x2 GetCursorPosition() const noexcept override;
        [[nodiscard]] f32x2 GetCursorDelta() const noexcept override;
        [[nodiscard]] WindowingBackendType GetBackendType() const noexcept override;

        /* --- COPY SEMANTICS --- */
        X11CursorManager(const X11CursorManager&) = delete;
        X11CursorManager& operator=(const X11CursorManager&) = delete;

        /* --- MOVE SEMANTICS --- */
        X11CursorManager(X11CursorManager&&) = delete;
        X11CursorManager& operator=(X11CursorManager&&) = delete;

        /* --- DESTRUCTOR --- */
        ~X11CursorManager() noexcept override = default;

    private:
        const X11Context& x11Context;
        const XID window;

        u32x2 windowSize = { 0, 0 };

        i32x2 cursorPosition = { 0, 0 };
        i32x2 lastCursorPosition = { 0, 0 };

        // Position, which the server last reported, measured downwards from the top of the window (it differs from that of the cursor, while the cursor is hidden)
        i32x2 serverCursorPosition = { 0, 0 };
        f32x2 relativeMotion = { 0, 0 };

        bool cursorShown = true;
        bool focused = false;

        // Hidden cursor is only captured (confined to the window, and kept at its center) while the window is focused, the same way as on Wayland
        bool captured = false;
        bool grabbed = false;

        friend class X11Window;
        void Update();
        void RegisterServerCursorMove(i32x2 position);
        void SetFocus(bool focus);
        void SetWindowSize(u32x2 size);

        void Capture();
        void Release();
        void Grab();

        [[nodiscard]] i32x2 GetServerCenter() const noexcept;
        [[nodiscard]] i32x2 ToServerPosition(i32x2 position) const noexcept;

    };

}
