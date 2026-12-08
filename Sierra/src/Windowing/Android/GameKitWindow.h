//
// Created by Nikolay Kanchevski on 14.12.23.
//

#pragma once

#include "../../Core/Base.h"

#if !SR_PLATFORM_ANDROID
    #error "Including the GameActivityWindow.h file is only allowed in Android builds!"
#endif

#include "../Window.h"
#include "GameKitTouchManager.h"
#include "../../Platform/Android/GameKitContext.h"

namespace Sierra
{

    class SIERRA_API GameKitWindow final : public Window
    {
    public:
        /* --- CONSTRUCTORS --- */
        GameKitWindow(const GameKitContext& gameKitContext, const WindowCreateInfo& createInfo);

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

        [[nodiscard]] WindowingBackendType GetBackendType() const override { return WindowingBackendType::GameKit; }
        [[nodiscard]] ANativeWindow* GetNativeWindow() const { return window; }

        /* --- DESTRUCTOR --- */
        ~GameKitWindow() override;

    private:
        const GameKitContext& gameKitContext;

        ANativeWindow* window;
        GameKitTouchManager touchManager;

        std::string title;
        bool minimized = false;
        bool closed = false;

        static void OnCommand(u32 command, void* userData);

    };

}
