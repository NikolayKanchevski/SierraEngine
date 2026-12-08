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
        explicit Win32Window(Win32Context& win32Context, const WindowCreateInfo& createInfo);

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
        [[nodiscard]] std::string GetTitle() const noexcept override;
        [[nodiscard]] i32x2 GetPosition() const noexcept override;
        [[nodiscard]] f32 GetOpacity() const noexcept override;

        [[nodiscard]] Dimensions2D GetDimensions() const noexcept override;
        [[nodiscard]] Dimensions2D GetFramebufferDimensions() const noexcept override;
        [[nodiscard]] f32 GetScaling() const noexcept override;

        [[nodiscard]] bool IsVisible() const noexcept override;
        [[nodiscard]] bool IsTransparent() const noexcept override;
        [[nodiscard]] bool IsMinimized() const noexcept override;
        [[nodiscard]] bool IsMaximized() const noexcept override;
        [[nodiscard]] bool IsFocused() const noexcept override;
        [[nodiscard]] bool IsClosed() const noexcept override;

        [[nodiscard]] InputManager* GetInputManager() noexcept override { return &inputManager; }
        [[nodiscard]] const InputManager* GetInputManager() const noexcept override { return &inputManager; }

        [[nodiscard]] CursorManager* GetCursorManager() noexcept override { return &cursorManager; }
        [[nodiscard]] const CursorManager* GetCursorManager() const noexcept override { return &cursorManager; }

        [[nodiscard]] TouchManager* GetTouchManager() noexcept override { return nullptr;  }
        [[nodiscard]] const TouchManager* GetTouchManager() const noexcept override { return nullptr;  }

        [[nodiscard]] WindowingBackendType GetBackendType() const noexcept override { return WindowingBackendType::Win32; }

        [[nodiscard]] HWND GetHwnd() const noexcept { return window; }
        [[nodiscard]] HINSTANCE GetHInstance() const noexcept { return win32Context.GetHInstance(); }

        /* --- MOVE SEMANTICS --- */
        Win32Window(Win32Window&&) = delete;
        Win32Window& operator=(Win32Window&&) = delete;

        /* --- COPY SEMANTICS --- */
        Win32Window(const Win32Window&) = delete;
        Win32Window& operator=(const Win32Window&) = delete;

        /* --- DESTRUCTOR --- */
        ~Win32Window() noexcept override;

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

        [[nodiscard]] DWORD GetStyle() const noexcept;
        [[nodiscard]] DWORD GetExStyle() const noexcept;
        [[nodiscard]] f32 GetDPIScaling() const noexcept;

        [[nodiscard]] u32x2 ToPhysicalSize(u32x2 logicalSize) const noexcept;
        [[nodiscard]] u32x2 ToLogicalSize(u32x2 physicalSize) const noexcept;
        [[nodiscard]] i32x2 ToPhysicalPosition(i32x2 logicalPosition) const noexcept;
        [[nodiscard]] i32x2 ToLogicalPosition(i32x2 physicalPosition) const noexcept;

        [[nodiscard]] u32x2 GetFrameSize(u32x2 physicalSize) const noexcept;
        [[nodiscard]] u32x2 GetConstrainedSize(u32x2 targetSize) const noexcept;
        [[nodiscard]] i32x2 QueryPosition() const noexcept;
        [[nodiscard]] u32x2 QuerySize() const noexcept;

        void ApplyAspectRatio(WPARAM edge, RECT& frameRect) const noexcept;
        void ReleaseStuckKeys();
        void Destroy() noexcept;

        friend class Win32Context;
        [[nodiscard]] LRESULT HandleWin32Message(UINT message, WPARAM wParam, LPARAM lParam);
        void HandleKeyMessage(UINT message, WPARAM wParam, LPARAM lParam);

    };

}
