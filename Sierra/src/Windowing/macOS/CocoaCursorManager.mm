//
// Created by Nikolay Kanchevski on 3.10.23.
//

#include "CocoaCursorManager.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    CocoaCursorManager::CocoaCursorManager(const NSWindow* givenWindow)
        : window(givenWindow)
    {
        // Mouse location is in points, so we convert to pixels
        const NSPoint mouseLocation = [givenWindow convertPointToBacking: [givenWindow mouseLocationOutsideOfEventStream]];
        cursorPosition = { static_cast<int32>(mouseLocation.x), static_cast<int32>(mouseLocation.y) };
        lastCursorPosition = cursorPosition;
    }

    /* --- POLLING METHODS --- */

    void CocoaCursorManager::RegisterCursorMove(const Vector2Int position)
    {
        cursorPosition = position;
        if (cursorShown) GetCursorMoveDispatcher().DispatchEvent(position);
    }

    void CocoaCursorManager::RegisterCursorMotion(const Vector2 eventDelta)
    {
        // The first event after moving the cursor also reports the distance it was moved by, which is not movement of the mouse
        const Vector2 motion = eventDelta - warpDelta;
        warpDelta = { 0.0f, 0.0f };

        // Events are in points, and downwards for positive values, while positions are in pixels, and upwards
        cursorMotion += Vector2(motion.x, -motion.y) * static_cast<float32>([window backingScaleFactor]);
    }

    /* --- SETTER METHODS --- */

    void CocoaCursorManager::SetCursorVisibility(const bool visible)
    {
        // Hiding and unhiding are counted by the system, so they must stay balanced
        if (visible == cursorShown) return;
        cursorShown = visible;

        // A hidden cursor is detached from the mouse, so that it stays in place while its movement is still reported (see GetCursorDelta())
        if (cursorShown) [NSCursor unhide];
        else [NSCursor hide];
        CGAssociateMouseAndMouseCursorPosition(cursorShown);
    }

    void CocoaCursorManager::SetCursorPosition(const Vector2Int position)
    {
        // Convert position from backing pixels to points, relative to the bottom left corner of the window
        const NSPoint windowPosition = [window convertPointFromBacking: NSMakePoint(position.x, position.y)];

        // Kept in the same units and direction as event deltas, as it is removed from that of the next event (see RegisterCursorMotion())
        const NSPoint currentWindowPosition = [window mouseLocationOutsideOfEventStream];
        warpDelta += Vector2(windowPosition.x - currentWindowPosition.x, currentWindowPosition.y - windowPosition.y);

        // Set mouse position (CoreGraphics takes Y coordinates from the top of the primary screen, which is not necessarily the screen of this window)
        const CGFloat primaryScreenHeight = CGDisplayBounds(CGMainDisplayID()).size.height;
        CGWarpMouseCursorPosition(CGPointMake(window.frame.origin.x + windowPosition.x, primaryScreenHeight - window.frame.origin.y - windowPosition.y));

        // Associating again ends the short period after a warp during which the system ignores mouse movement
        CGAssociateMouseAndMouseCursorPosition(cursorShown);

        // Moving the cursor is not movement of the mouse, so it is not reported as such
        cursorPosition = position;
        lastCursorPosition = position;
    }

    /* --- GETTER METHODS --- */

    bool CocoaCursorManager::IsCursorVisible() const noexcept
    {
        return cursorShown;
    }

    Vector2Int CocoaCursorManager::GetCursorPosition() const noexcept
    {
        return cursorPosition;
    }

    Vector2 CocoaCursorManager::GetCursorDelta() const noexcept
    {
        // A hidden cursor does not move, so movement of the mouse is used instead
        if (!cursorShown) return cursorMotion;
        return -Vector2(lastCursorPosition.x - cursorPosition.x, lastCursorPosition.y - cursorPosition.y);
    }

    WindowingBackendType CocoaCursorManager::GetBackendType() const noexcept
    {
        return WindowingBackendType::Cocoa;
    }

    /* --- POLLING METHODS --- */

    void CocoaCursorManager::Update()
    {
        // Cursor still moves over windows which are not key (and right clicks do not make them key), so the delta must start over regardless, or it would keep growing
        lastCursorPosition = cursorPosition;
        cursorMotion = { 0.0f, 0.0f };
    }

}