//
// Created by Nikolay Kanchevski on 21.08.23.
//

#pragma once

#include "../../Core/Base.h"

#if !SR_PLATFORM_WINDOWS
    #error "Including the Win32Window.h file is only allowed in Windows builds!"
#endif

#include "../Window.h"

#include "Win32InputManager.h"
#include "Win32CursorManager.h"
#include "../../Platform/Windows/Win32Context.h"

namespace Sierra
{

    class SIERRA_API Win32Window final : public Window
    {
    public:
        /* --- CONSTRUCTORS --- */
        Win32Window(Win32Context& win32Context, HWND window, const WindowCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Update() override;
        void Minimize() override;
        void Maximize() override;
        void Restore() override;
        void Show() override;
        void Hide() override;
        void RequestFocus(WindowFocusRequestType requestType) override;
        void Focus() override;
        void Close() override;

        /* --- SETTER METHODS --- */
        void SetTitle(std::string_view title) override;
        void SetPosition(i32x2 position) override;
        void SetSize(Dimensions2D size) override;
        void SetSizeLimits(Dimensions2D minimumSize, Dimensions2D maximumSize) override;
        void SetAspectRatio(u32 numerator, u32 denominator) override;
        void SetOpacity(f32 opacity) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::string GetTitle() const override;
        [[nodiscard]] i32x2 GetPosition() const override;
        [[nodiscard]] f32 GetOpacity() const override;

        [[nodiscard]] Dimensions2D GetDimensions() const override;
        [[nodiscard]] Dimensions2D GetFramebufferDimensions() const override;
        [[nodiscard]] f32 GetScaling() const override;

        [[nodiscard]] bool IsVisible() const override;
        [[nodiscard]] bool IsTransparent() const override;
        [[nodiscard]] bool IsMinimized() const override;
        [[nodiscard]] bool IsMaximized() const override;
        [[nodiscard]] bool IsFocused() const override;
        [[nodiscard]] bool IsClosed() const override;

        [[nodiscard]] InputManager* GetInputManager() override { return &inputManager; }
        [[nodiscard]] const InputManager* GetInputManager() const override { return &inputManager; }

        [[nodiscard]] CursorManager* GetCursorManager() override { return &cursorManager; }
        [[nodiscard]] const CursorManager* GetCursorManager() const override { return &cursorManager; }

        [[nodiscard]] TouchManager* GetTouchManager() override { return nullptr;  }
        [[nodiscard]] const TouchManager* GetTouchManager() const override { return nullptr;  }

        [[nodiscard]] WindowingBackendType GetBackendType() const override { return WindowingBackendType::Win32; }

        [[nodiscard]] HWND GetHwnd() const { return window; }
        [[nodiscard]] HINSTANCE GetHInstance() const { return win32Context.GetHInstance(); }

        /* --- DESTRUCTOR --- */
        ~Win32Window() override;

    private:
        Win32Context& win32Context;
        HWND window = nullptr;

        Win32InputManager inputManager;
        Win32CursorManager cursorManager;

        std::string title = { };
        bool resizable = false;

        // DPI of the monitor the window is on, which its logical units get scaled by (96 being an unscaled one)
        UINT dpi = USER_DEFAULT_SCREEN_DPI;

        u32x2 size = { 0, 0 };
        i32x2 lastPosition = { 0, 0 };

        u32x2 minimumSize = { 0, 0 };
        u32x2 maximumSize = { 0, 0 };
        u32x2 aspectRatio = { 0, 0 };

        bool closed = false;
        bool focused = false;
        bool minimized = false;
        bool maximized = false;

        [[nodiscard]] DWORD GetStyle() const;
        [[nodiscard]] DWORD GetExStyle() const;
        [[nodiscard]] f32 GetDPIScaling() const;

        [[nodiscard]] u32x2 ToPhysicalSize(u32x2 logicalSize) const;
        [[nodiscard]] u32x2 ToLogicalSize(u32x2 physicalSize) const;
        [[nodiscard]] i32x2 ToPhysicalPosition(i32x2 logicalPosition) const;
        [[nodiscard]] i32x2 ToLogicalPosition(i32x2 physicalPosition) const;

        [[nodiscard]] u32x2 GetFrameSize(u32x2 physicalSize) const;
        [[nodiscard]] u32x2 GetConstrainedSize(u32x2 targetSize) const;
        [[nodiscard]] i32x2 QueryPosition() const;
        [[nodiscard]] u32x2 QuerySize() const;

        void ApplyAspectRatio(WPARAM edge, RECT& frameRect) const;
        void ReleaseStuckKeys();
        void Destroy();

        friend class Win32Context;
        [[nodiscard]] LRESULT HandleWin32Message(UINT message, WPARAM wParam, LPARAM lParam);
        void HandleKeyMessage(UINT message, WPARAM wParam, LPARAM lParam);

    };

}
