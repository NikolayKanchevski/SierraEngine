//
// Created by Nikolay Kanchevski on 20.10.23.
//

#pragma once

#include "../../Core/Base.h"

#if !SR_PLATFORM_WINDOWS
    #error "Including the Win32CursorManager.h file is only allowed in Windows builds!"
#endif

#include "../CursorManager.h"

#include "../../Platform/Windows/Win32Context.h"

namespace Sierra
{

    class SIERRA_API Win32CursorManager final : public CursorManager
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit Win32CursorManager(HWND window, u32x2 windowSize);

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
        Win32CursorManager(const Win32CursorManager&) = delete;
        Win32CursorManager& operator=(const Win32CursorManager&) = delete;

        /* --- MOVE SEMANTICS --- */
        Win32CursorManager(Win32CursorManager&&) = delete;
        Win32CursorManager& operator=(Win32CursorManager&&) = delete;

        /* --- DESTRUCTOR --- */
        ~Win32CursorManager() noexcept override = default;

    private:
        HWND window = nullptr;
        u32x2 windowSize = { 0, 0 };

        i32x2 cursorPosition = { 0, 0 };
        i32x2 lastCursorPosition = { 0, 0 };

        bool cursorShown = true;

        friend class Win32Window;
        void Update(bool focused);
        void SetWindowSize(u32x2 size);
        void WarpCursor(i32x2 physicalPosition);
        void ApplyCursor() const;
        [[nodiscard]] bool IsCursorOverClientArea() const;

    };

}
