//
// Created by Nikolay Kanchevski on 10.28.23.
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
        explicit X11CursorManager(const X11Context& x11Context, XID window, Vector2UInt windowSize);

        /* --- POLLING METHODS --- */
        void RegisterCursorMove(Vector2Int position) override;

        /* --- SETTER METHODS --- */
        void SetCursorVisibility(bool visible) override;
        void SetCursorPosition(Vector2Int position) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool IsCursorVisible() const noexcept override;
        [[nodiscard]] Vector2Int GetCursorPosition() const noexcept override;
        [[nodiscard]] Vector2 GetCursorDelta() const noexcept override;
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

        Vector2UInt windowSize = { 0, 0 };

        Vector2Int cursorPosition = { 0, 0 };
        Vector2Int lastCursorPosition = { 0, 0 };

        // Position, which the server last reported, measured downwards from the top of the window (it differs from that of the cursor, while the cursor is hidden)
        Vector2Int serverCursorPosition = { 0, 0 };
        Vector2 relativeMotion = { 0, 0 };

        bool cursorShown = true;
        bool focused = false;

        // Hidden cursor is only captured (confined to the window, and kept at its center) while the window is focused, the same way as on Wayland
        bool captured = false;
        bool grabbed = false;

        friend class X11Window;
        void Update();
        void RegisterServerCursorMove(Vector2Int position);
        void SetFocus(bool focus);
        void SetWindowSize(Vector2UInt size);

        void Capture();
        void Release();
        void Grab();

        [[nodiscard]] Vector2Int GetServerCenter() const noexcept;
        [[nodiscard]] Vector2Int ToServerPosition(Vector2Int position) const noexcept;

    };

}
