//
// Created by Nikolay Kanchevski on 10.8.26.
//

#pragma once

#include "../../../Core/Base.h"

#if !SR_PLATFORM_LINUX
    #error "Including the WaylandWindow.h file is only allowed in Linux builds!"
#endif

#include "../../Window.h"

#include "WaylandContext.h"
#include "WaylandInputManager.h"
#include "WaylandCursorManager.h"

namespace Sierra
{

    class SIERRA_API WaylandWindow final : public Window
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit WaylandWindow(WaylandContext& waylandContext, const WindowCreateInfo& createInfo);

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

        [[nodiscard]] WindowingBackendType GetBackendType() const noexcept override { return WindowingBackendType::Wayland; }

        [[nodiscard]] wl_surface* GetSurface() const noexcept { return surface; }
        [[nodiscard]] wl_display* GetDisplay() const noexcept { return waylandContext.GetDisplay(); }
        [[nodiscard]] const WaylandScreen* GetScreen() const noexcept;

        /* --- COPY SEMANTICS --- */
        WaylandWindow(const WaylandWindow&) = delete;
        WaylandWindow& operator=(const WaylandWindow&) = delete;

        /* --- MOVE SEMANTICS --- */
        WaylandWindow(WaylandWindow&&) = delete;
        WaylandWindow& operator=(WaylandWindow&&) = delete;

        /* --- DESTRUCTOR --- */
        ~WaylandWindow() noexcept override;

    private:
        struct Callbacks;
        WaylandContext& waylandContext;

        WaylandInputManager inputManager;
        WaylandCursorManager cursorManager;

        std::string title = { };
        bool resizable = false;

        wl_surface* surface = nullptr;
        std::vector<wl_output*> outputs = { };

        // Decorated windows are managed by libdecor, or otherwise by the shell directly, when it is unavailable (never both)
        libdecor_frame* libdecorFrame = nullptr;
        xdg_surface* xdgSurface = nullptr;
        xdg_toplevel* xdgToplevel = nullptr;
        zxdg_toplevel_decoration_v1* xdgDecoration = nullptr;
        xdg_activation_token_v1* activationToken = nullptr;

        wp_viewport* viewport = nullptr;
        wp_fractional_scale_v1* fractionalScale = nullptr;
        u32 fractionalScaleNumerator = 120;
        i32 bufferScale = 1;

        u32x2 size = { 0, 0 };
        u32x2 framebufferSize = { 0, 0 };
        u32x2 floatingSize = { 0, 0 };

        u32x2 minimumSize = { 0, 0 };
        u32x2 maximumSize = { 0, 0 };
        u32 aspectRatioNumerator = 0;
        u32 aspectRatioDenominator = 0;

        struct ToplevelState
        {
            u32x2 size = { 0, 0 };
            bool maximized = false;
            bool fullscreen = false;
            bool activated = false;
        };
        ToplevelState pendingToplevelState = { };

        bool configured = false;
        bool maximized = false;
        bool fullscreen = false;
        bool focused = false; // Set by activation, as keyboard focus also leaves for compositor grabs (such as window switchers)

        bool closeRequested = false;
        bool closed = false;

        void CreateShellObjects();
        void DestroyShellObjects() noexcept;

        void Configure(u32x2 newSize, bool newMaximized, bool newFullscreen, bool newActivated);
        bool Resize(u32x2 newSize);
        void SetFocused(bool newFocused);

        void ApplySizeLimits() const noexcept;
        void RequestActivation(bool takeFocus);

        void UpdateBufferScale();
        void UpdateFramebufferSize();
        void UpdateOpaqueRegion() const noexcept;

        [[nodiscard]] bool IsFloating() const noexcept { return !maximized && !fullscreen; }
        [[nodiscard]] u32x2 GetAspectRatioFittedSize(u32x2 targetSize) const noexcept;
        [[nodiscard]] i32x2 SurfaceToCursorPosition(f32x2 surfacePosition) const noexcept;

        // Input and screens are tracked by the context, which notifies the windows they concern
        friend class WaylandContext;

        void HandlePointerEnter(f32x2 position);
        void HandlePointerLeave();
        void HandlePointerMotion(f32x2 position);
        void HandlePointerButton(u32 buttonCode, bool pressed);
        void HandlePointerScroll(f32x2 scroll);

        void HandleKeyboardLeave();
        void HandleKey(u32 scancode, bool pressed);

        void HandleScreenRemoval(const WaylandScreen& screen);

    };

}
