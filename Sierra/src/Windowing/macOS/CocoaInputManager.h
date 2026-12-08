//
// Created by Nikolay Kanchevski on 19.09.23.
//

#pragma once

#include "../../Core/Base.h"

#if !SR_PLATFORM_macOS
    #error "Including the CocoaInputManager.h file is only allowed in macOS builds!"
#endif

#include "../InputManager.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API Key KeyCodeToKey(u32 keyCode);
    [[nodiscard]] SIERRA_API MouseButton ButtonNumberToMouseButton(u32 buttonNumber);

    class SIERRA_API CocoaInputManager final : public InputManager
    {
    public:
        /* --- CONSTRUCTORS --- */
        CocoaInputManager();

        /* --- POLLING METHODS --- */
        void RegisterKeyPress(Key key) override;
        void RegisterKeyRelease(Key key) override;

        void RegisterMouseButtonPress(MouseButton mouseButton) override;
        void RegisterMouseButtonRelease(MouseButton mouseButton) override;
        void RegisterMouseScroll(f32x2 scroll) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool IsKeyPressed(Key key) const override;
        [[nodiscard]] bool IsKeyHeld(Key key) const override;
        [[nodiscard]] bool IsKeyReleased(Key key) const override;
        [[nodiscard]] bool IsKeyResting(Key key) const override;

        [[nodiscard]] bool IsMouseButtonPressed(MouseButton mouseButton) const override;
        [[nodiscard]] bool IsMouseButtonHeld(MouseButton mouseButton) const override;
        [[nodiscard]] bool IsMouseButtonReleased(MouseButton mouseButton) const override;
        [[nodiscard]] bool IsMouseButtonResting(MouseButton mouseButton) const override;
        [[nodiscard]] f32x2 GetMouseScroll() const override;

        [[nodiscard]] WindowingBackendType GetBackendType() const override;

    private:
        std::array<InputAction, KEY_COUNT> lastKeyStates { };
        std::array<InputAction, KEY_COUNT> keyStates { };

        std::array<InputAction, MOUSE_BUTTON_COUNT> lastMouseButtonStates { };
        std::array<InputAction, MOUSE_BUTTON_COUNT> mouseButtonStates { };
        f32x2 mouseScroll = { 0.0f, 0.0f };

        friend class CocoaWindow;
        void Update();

    };

}
