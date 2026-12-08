//
// Created by Nikolay Kanchevski on 17.10.23.
//

#pragma once

#include "../../Core/Base.h"

#if !SR_PLATFORM_WINDOWS
    #error "Including the Win32InputManager.h file is only allowed in Windows builds!"
#endif

#include "../InputManager.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */
    // Translates a virtual key code, which does not tell left and right keys apart (they are distinguished by the window, which knows their scan codes)
    [[nodiscard]] SIERRA_API Key VirtualKeyCodeToKey(u32 virtualKeyCode);

    class SIERRA_API Win32InputManager final : public InputManager
    {
    public:
        /* --- CONSTRUCTORS --- */
        Win32InputManager() = default;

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

        f32x2 mouseScroll = { 0, 0 };

        friend class Win32Window;
        void Update();
        void ReleaseKeys();
        void ReleaseMouseButtons();

        [[nodiscard]] bool IsKeyDown(Key key) const;
        [[nodiscard]] bool IsAnyMouseButtonDown() const;

    };

}
