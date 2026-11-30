//
// Created by Nikolay Kanchevski on 30.11.26.
//

#include "FlyCameraController.h"

namespace SierraEngine
{

    namespace
    {
        constexpr float32 MOVE_SPEED = 15.0f; // Units per second
        constexpr float32 LOOK_SPEED = 0.20f; // Degrees per pixel moved, which is not scaled by time, as the cursor delta already is this frame's movement
        constexpr float32 ZOOM_SPEED = 0.05f; // Units per unit scrolled
    }

    /* --- POLLING METHODS --- */

    void FlyCameraController::Control(const ApplicationFrame& applicationFrame, EditorCamera& editorCamera)
    {
        const Sierra::InputManager* inputManager = applicationFrame.inputManager;
        if (inputManager == nullptr) return;

        Transform& eye = editorCamera.eye;
        if (const float32 scroll = inputManager->GetMouseScroll().y; scroll != 0.0f) eye.SetPosition(eye.GetPosition() + eye.GetForwardDirection() * scroll * ZOOM_SPEED);

        const Sierra::CursorManager* cursorManager = applicationFrame.cursorManager;
        if (cursorManager == nullptr || !inputManager->IsMouseButtonHeld(Sierra::MouseButton::Right)) return;

        Rotate(eye, cursorManager->GetCursorDelta() * LOOK_SPEED);

        Vector3 direction = { 0.0f, 0.0f, 0.0f };
        if (inputManager->IsKeyHeld(Sierra::Key::W)) direction += eye.GetForwardDirection();
        if (inputManager->IsKeyHeld(Sierra::Key::S)) direction += eye.GetBackwardDirection();
        if (inputManager->IsKeyHeld(Sierra::Key::A)) direction += eye.GetLeftDirection();
        if (inputManager->IsKeyHeld(Sierra::Key::D)) direction += eye.GetRightDirection();
        if (inputManager->IsKeyHeld(Sierra::Key::E) || inputManager->IsKeyHeld(Sierra::Key::Space)) direction += eye.GetUpDirection();
        if (inputManager->IsKeyHeld(Sierra::Key::Q) || inputManager->IsKeyHeld(Sierra::Key::LeftControl)) direction += eye.GetDownDirection();

        if (glm::length(direction) == 0.0f) return;

        const float32 moveDistance = MOVE_SPEED * applicationFrame.timeStep;
        eye.SetPosition(eye.GetPosition() + glm::normalize(direction) * moveDistance);
    }

}
