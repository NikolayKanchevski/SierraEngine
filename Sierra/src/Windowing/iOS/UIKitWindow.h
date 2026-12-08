//
// Created by Nikolay Kanchevski on 26.09.23.
//

#pragma once

#include "../../Core/Base.h"

#if !SR_PLATFORM_iOS
    #error "Including the UIKitWindow.h file is only allowed in iOS builds!"
#endif

#if defined(__OBJC__)
    #include <UIKit/UIKit.h>
#else
    namespace Sierra
    {
        #define nil nullptr
        using UIWindow = void;
        using UIViewController = void;
        using UIView = void;
    }
#endif

#include "../Window.h"

#include "UIKitTouchManager.h"
#include "../../Platform/iOS/UIKitContext.h"

namespace Sierra
{

    class SIERRA_API UIKitWindow final : public Window
    {
    public:
        /* --- CONSTRUCTORS --- */
        UIKitWindow(const UIKitContext& uiKitContext, const WindowCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Update() override;
        void Minimize() override;
        void Maximize() override;
        void Show() override;
        void Hide() override;
        void Focus() override;
        void Close() override;

        /* --- SETTER METHODS --- */
        void SetTitle(std::string_view title) override;
        void SetPosition(i32x2 position) override;
        void SetSize(u32x2 size) override;
        void SetOpacity(f32 opacity) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::string_view GetTitle() const override;
        [[nodiscard]] i32x2 GetPosition() const override;
        [[nodiscard]] u32 GetWidth() const override;
        [[nodiscard]] u32 GetHeight() const override;
        [[nodiscard]] u32 GetFramebufferWidth() const override;
        [[nodiscard]] u32 GetFramebufferHeight() const override;
        [[nodiscard]] f32 GetOpacity() const override;

        [[nodiscard]] bool IsClosed() const override;
        [[nodiscard]] bool IsMinimized() const override;
        [[nodiscard]] bool IsMaximized() const override;
        [[nodiscard]] bool IsFocused() const override;
        [[nodiscard]] bool IsHidden() const override;

        [[nodiscard]] InputManager* GetInputManager() override { return nullptr; }
        [[nodiscard]] const InputManager* GetInputManager() const override { return nullptr; }

        [[nodiscard]] CursorManager* GetCursorManager() override { return nullptr; }
        [[nodiscard]] const CursorManager* GetCursorManager() const override { return nullptr; }

        [[nodiscard]] TouchManager* GetTouchManager() override { return &touchManager;  }
        [[nodiscard]] const TouchManager* GetTouchManager() const override { return &touchManager;  }

        [[nodiscard]] WindowingBackendType GetBackendType() const override { return WindowingBackendType::UIKit; }
        [[nodiscard]] UIWindow* GetUIWindow() const { return window; }
        [[nodiscard]] ScreenOrientation GetAllowedOrientations() const { return allowedOrientations; }

        [[nodiscard]] UIViewController* GetUIViewController() const { return viewController; }
        [[nodiscard]] UIView* GetUIView() const { return view; }

        /* --- DESTRUCTOR --- */
        ~UIKitWindow() override;

    private:
        const UIKitContext* uiKitContext;
        
        UIWindow* window = nil;
        UIViewController* viewController = nil;
        UIView* view = nil;

        UIKitTouchManager touchManager;

        std::string title;
        bool minimized = false;
        bool closed = false;
        ScreenOrientation allowedOrientations = ScreenOrientation::Unknown;

    public:
        #if defined(__OBJC__) && defined(UIKIT_WINDOW_IMPLEMENTATION)
            /* --- EVENTS --- */
            void ApplicationDidEnterBackground();
            void ApplicationWillEnterForeground();
            void SceneDidDisconnect();
        #endif

    };

}
