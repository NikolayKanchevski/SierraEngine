//
// Created by Nikolay Kanchevski on 12.11.26.
//

#pragma once

#include "../../../Core/Base.h"

#if !SR_PLATFORM_LINUX
    #error "Including the WaylandInputManager.h file is only allowed in Linux builds!"
#endif

#include "../../InputManager.h"

namespace Sierra
{

    class SIERRA_API WaylandInputManager final : public InputManager
    {
    public:
        /* --- CONSTRUCTORS --- */
        WaylandInputManager() = default;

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

        /* --- CONVERSIONS --- */
        [[nodiscard]] static Key ScancodeToKey(u32 scancode);
        [[nodiscard]] static MouseButton ButtonCodeToMouseButton(u32 buttonCode);

    private:
        std::array<InputAction, KEY_COUNT> lastKeyStates { };
        std::array<InputAction, KEY_COUNT> keyStates { };

        std::array<InputAction, MOUSE_BUTTON_COUNT> lastMouseButtonStates { };
        std::array<InputAction, MOUSE_BUTTON_COUNT> mouseButtonStates { };

        f32x2 mouseScroll = { 0, 0 };

        friend class WaylandWindow;
        void Update();
        void ReleaseKeys();
        void ReleaseMouseButtons();

    };

}
