//
// Created by Nikolay Kanchevski on 17.08.23.
//

#pragma once

#include "../../Core/Base.h"

#if !SR_PLATFORM_macOS
    #error "Including the CocoaWindow.h file is only allowed in macOS builds!"
#endif

#if defined(__OBJC__)
    #include <Cocoa/Cocoa.h>
#else
    namespace Sierra
    {
        #define nil nullptr
        using NSView = void;
        using NSWindow = void;
    }
#endif

#include "../Window.h"

#include "CocoaInputManager.h"
#include "CocoaCursorManager.h"
#include "../../Platform/macOS/CocoaContext.h"

namespace Sierra
{

    class SIERRA_API CocoaWindow final : public Window
    {
    public:
        /* --- CONSTRUCTORS --- */
        CocoaWindow(const CocoaContext& cocoaContext, const WindowCreateInfo& createInfo);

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

        [[nodiscard]] WindowingBackendType GetBackendType() const override { return WindowingBackendType::Cocoa; }

        [[nodiscard]] const NSWindow* GetNSWindow() const { return window; }
        [[nodiscard]] const NSView* GetNSView() const { return view; }

        /* --- DESTRUCTOR --- */
        ~CocoaWindow() override;

    private:
        const CocoaContext* cocoaContext;

        void* /* CocoaWindowDelegate* */ delegate = nil;
        NSWindow* window = nil;
        NSView* view = nil;

        CocoaInputManager inputManager;
        CocoaCursorManager cursorManager;

        bool maximized = false;
        bool closed = false;

        [[nodiscard]] u32 GetTitleBarHeight() const;

    public:
    #if defined(__OBJC__) && defined(COCOA_WINDOW_IMPLEMENTATION)
        /* --- EVENTS --- */
        void WindowShouldClose();
        void WindowDidResize(const NSNotification* notification);
        void WindowDidMove(const NSNotification* notification);
        void WindowDidMiniaturize(const NSNotification* notification);
        void WindowDidBecomeKey(const NSNotification* notification);
        void WindowDidResignKey(const NSNotification* notification);
        void WindowDidChangeBackingProperties();
    #endif

    };

}