//
// Created by Nikolay Kanchevski on 10.28.23.
//

#include "X11CursorManager.h"

#include <X11/Xlib.h>
#include <X11/extensions/Xfixes.h>

namespace Sierra
{

    namespace
    {
        constexpr uint POINTER_GRAB_EVENT_MASK = PointerMotionMask | ButtonPressMask | ButtonReleaseMask;
    }

    /* --- CONSTRUCTORS --- */

    X11CursorManager::X11CursorManager(const X11Context& givenX11Context, const XID givenWindow, const Vector2UInt givenWindowSize)
        : x11Context(givenX11Context), window(givenWindow), windowSize(givenWindowSize)
    {
        XID rootWindow = None;
        XID childWindow = None;
        int xRootCursorPosition = 0;
        int yRootCursorPosition = 0;
        int xChildCursorPosition = 0;
        int yChildCursorPosition = 0;
        uint mask = 0;

        if (XQueryPointer(givenX11Context.GetDisplay(), givenWindow, &rootWindow, &childWindow, &xRootCursorPosition, &yRootCursorPosition, &xChildCursorPosition, &yChildCursorPosition, &mask))
        {
            serverCursorPosition = { xChildCursorPosition, yChildCursorPosition };

            // Cursor's Y coordinate is measured upwards from the bottom of the window
            cursorPosition = { xChildCursorPosition, static_cast<int32>(givenWindowSize.y) - yChildCursorPosition };
        }

        lastCursorPosition = cursorPosition;
    }

    /* --- POLLING METHODS --- */

    void X11CursorManager::RegisterCursorMove(const Vector2Int position)
    {
        cursorPosition = position;
        if (cursorShown && cursorPosition != lastCursorPosition) GetCursorMoveDispatcher().DispatchEvent(GetCursorPosition());
    }

    /* --- SETTER METHODS --- */

    void X11CursorManager::SetCursorVisibility(const bool visible)
    {
        if (visible == cursorShown) return;
        cursorShown = visible;

        if (!cursorShown)
        {
            // Hidden cursor stays where it is (which is also where it reappears), while its motion is measured from where the server last saw it
            serverCursorPosition = ToServerPosition(cursorPosition);
            relativeMotion = { 0, 0 };

            if (focused) Capture();
        }
        else
        {
            if (captured) Release();
            lastCursorPosition = cursorPosition;
        }
    }

    void X11CursorManager::SetCursorPosition(const Vector2Int position)
    {
        // NOTE: Cursor is only moved while hidden, which sets where it is to reappear, the same way as on Wayland (where visible cursors cannot be moved)
        if (cursorShown) return;

        // Reset mouse delta
        lastCursorPosition = position;
        cursorPosition = position;
    }

    /* --- GETTER METHODS --- */

    bool X11CursorManager::IsCursorVisible() const noexcept
    {
        return cursorShown;
    }

    Vector2Int X11CursorManager::GetCursorPosition() const noexcept
    {
        // NOTE: Server reports positions in physical pixels (those of the framebuffer), which is what cursor positions are measured in on every platform
        return cursorPosition;
    }

    Vector2 X11CursorManager::GetCursorDelta() const noexcept
    {
        // Hidden cursor stays in place, so its motion is tracked separately, as relative motion is on Wayland
        if (!cursorShown) return relativeMotion;
        return { cursorPosition.x - lastCursorPosition.x, cursorPosition.y - lastCursorPosition.y };
    }

    WindowingBackendType X11CursorManager::GetBackendType() const noexcept
    {
        return WindowingBackendType::X11;
    }

    /* --- PRIVATE METHODS --- */

    void X11CursorManager::Update()
    {
        // State of the current frame becomes that of the last one, before events are read
        lastCursorPosition = cursorPosition;
        relativeMotion = { 0, 0 };

        if (!captured) return;
        if (!grabbed) Grab();

        // Hidden cursor is kept at the center of the window, so that it never reaches an edge of it, however far it is moved
        const Vector2Int center = GetServerCenter();
        if (serverCursorPosition == center) return;

        XWarpPointer(x11Context.GetDisplay(), None, window, 0, 0, 0, 0, center.x, center.y);
        XFlush(x11Context.GetDisplay());
    }

    void X11CursorManager::RegisterServerCursorMove(const Vector2Int position)
    {
        if (!cursorShown)
        {
            // Moves onto the center are the cursor being re-centered, rather than moved (motion is measured upwards, as positions are)
            if (captured && position != GetServerCenter()) relativeMotion += Vector2(position.x - serverCursorPosition.x, serverCursorPosition.y - position.y);
            serverCursorPosition = position;
            return;
        }

        serverCursorPosition = position;

        // Cursor's Y coordinate is measured upwards from the bottom of the window
        RegisterCursorMove({ position.x, static_cast<int32>(windowSize.y) - position.y });
    }

    void X11CursorManager::SetFocus(const bool focus)
    {
        focused = focus;
        if (cursorShown) return;

        // Hidden cursor is let go of, while another window is focused, and captured again, once this one is
        if (focused && !captured) Capture();
        else if (!focused && captured) Release();
    }

    void X11CursorManager::SetWindowSize(const Vector2UInt size)
    {
        windowSize = size;
    }

    void X11CursorManager::Capture()
    {
        Display* const display = x11Context.GetDisplay();

        // XFixes hides the cursor altogether (rather than giving it an empty image), which is what lets XWayland lock the pointer, and move it while hidden
        if (x11Context.GetXfixesExtension().IsSupported()) XFixesHideCursor(display, window);
        else XDefineCursor(display, window, x11Context.GetInvisibleCursor());

        captured = true;
        Grab();

        XFlush(display);
    }

    void X11CursorManager::Release()
    {
        Display* const display = x11Context.GetDisplay();

        // Cursor is moved back to where it was hidden before it is shown, as XWayland only lets hidden cursors be moved
        const Vector2Int position = ToServerPosition(cursorPosition);
        XWarpPointer(display, None, window, 0, 0, 0, 0, position.x, position.y);
        serverCursorPosition = position;

        if (grabbed) XUngrabPointer(display, CurrentTime);
        if (x11Context.GetXfixesExtension().IsSupported()) XFixesShowCursor(display, window);
        else XUndefineCursor(display, window);

        captured = false;
        grabbed = false;

        // Motion, which happened while the cursor was hidden, has already been accounted for, so its events, which are yet to be read, are dropped
        XSync(display, False);
        XEvent event = { };
        while (XCheckTypedWindowEvent(display, window, MotionNotify, &event)) { }
    }

    void X11CursorManager::Grab()
    {
        // Pointer is confined to the window, so it cannot leave it in between being re-centered (this fails while another client holds a grab, so it is retried every update)
        grabbed = XGrabPointer(x11Context.GetDisplay(), window, True, POINTER_GRAB_EVENT_MASK, GrabModeAsync, GrabModeAsync, window, x11Context.GetInvisibleCursor(), CurrentTime) == GrabSuccess;
    }

    Vector2Int X11CursorManager::GetServerCenter() const noexcept
    {
        return { static_cast<int32>(windowSize.x) / 2, static_cast<int32>(windowSize.y) / 2 };
    }

    Vector2Int X11CursorManager::ToServerPosition(const Vector2Int position) const noexcept
    {
        // Position is measured upwards from the bottom of the window, while the server measures it downwards from the top
        return { position.x, static_cast<int32>(windowSize.y) - position.y };
    }

}
