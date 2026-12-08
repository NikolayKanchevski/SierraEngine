//
// Created by Nikolay Kanchevski on 26.08.23.
//

#pragma once

#include "../../../Core/Base.h"

#if !SR_PLATFORM_LINUX
    #error "Including the X11Window.h file is only allowed in Linux builds!"
#endif

#include "../../Window.h"

#include "X11Context.h"
#include "X11InputManager.h"
#include "X11CursorManager.h"

namespace Sierra
{

    class SIERRA_API X11Window final : public Window
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit X11Window(X11Context& x11Context, XID window, const WindowCreateInfo& createInfo);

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

        [[nodiscard]] WindowingBackendType GetBackendType() const override { return WindowingBackendType::X11; }

        [[nodiscard]] XID GetX11Window() const { return window; }
        [[nodiscard]] Display* GetDisplay() const { return x11Context.GetDisplay(); }

        /* --- DESTRUCTOR --- */
        ~X11Window() override;

    private:
        X11Context& x11Context;
        XID window;

        X11InputManager inputManager;
        X11CursorManager cursorManager;

        std::string title = { };
        bool resizable = false;

        // Decorations, which the window manager draws around the window: [ Left | Right | Top | Bottom ]
        i32x4 extents = { 0, 0, 0, 0 };

        // Size of the window's content in physical pixels, which is kept up to date with the server, as it is needed often
        u32x2 size = { 0, 0 };
        i32x2 lastPosition = { 0, 0 };

        // Constraints of the window's content in logical units, which the window manager is asked to respect (zero stands for no constraint along that axis)
        u32x2 minimumSize = { 0, 0 };
        u32x2 maximumSize = { 0, 0 };
        u32x2 aspectRatio = { 0, 0 };

        // Geometry to go back to, when restoring a window, which had to be maximized without the help of a window manager (in physical units)
        i32x2 unmaximizedPosition = { 0, 0 };
        u32x2 unmaximizedSize = { 0, 0 };

        bool closed = false;
        bool mapPending = true;
        bool mapped = false;
        bool focused = false;
        bool minimized = false;
        bool maximized = false;
        bool attentionRequested = false;

        void SetSizeHints(u32x2 fixedSize) const;
        void SetUrgencyHint(bool urgent) const;
        void ApplyTitle() const;
        void ReadFrameExtents();
        [[nodiscard]] bool ReadMinimized() const;
        [[nodiscard]] bool ReadMaximized() const;
        [[nodiscard]] bool IsWindowStateSupported() const;
        [[nodiscard]] i32x2 QueryPosition() const;
        [[nodiscard]] u32x2 GetConstrainedSize(u32x2 targetSize) const;
        void Destroy();

        // Events are read by the context, which routes them to the windows they concern
        friend class X11Context;
        void HandleX11Event(XEvent& event);

    };

}
