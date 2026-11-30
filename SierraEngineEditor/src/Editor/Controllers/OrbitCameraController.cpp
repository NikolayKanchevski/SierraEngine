//
// Created by Nikolay Kanchevski on 30.11.26.
//

#include "OrbitCameraController.h"

namespace SierraEngine
{

    namespace
    {
        constexpr float32 ORBIT_SPEED = 0.30f; // Degrees per pixel moved
        constexpr float32 ZOOM_SPEED = 0.01f; // Fraction of the distance per unit scrolled
        constexpr float32 MIN_DISTANCE = 0.1f;
    }

    /* --- CONSTRUCTORS --- */

    OrbitCameraController::OrbitCameraController(const OrbitCameraControllerCreateInfo& createInfo) noexcept
        : distance(glm::max(createInfo.distance, MIN_DISTANCE))
    {
        // TODO: Dynamic distance using depth map
    }

    /* --- POLLING METHODS --- */

    void OrbitCameraController::Control(const ApplicationFrame& applicationFrame, EditorCamera& editorCamera)
    {
        const Sierra::InputManager* inputManager = applicationFrame.inputManager;
        if (inputManager == nullptr) return;

        const bool orbiting = applicationFrame.cursorManager != nullptr && inputManager->IsMouseButtonHeld(Sierra::MouseButton::Right);
        const float32 scroll = inputManager->GetMouseScroll().y;
        if (!orbiting && scroll == 0.0f) return;

        // The target is not stored, but kept [distance] in front of the eye, so that wherever the eye is moved, it orbits around what is in front of it
        Transform& eye = editorCamera.eye;
        const Vector3 target = eye.GetPosition() + eye.GetForwardDirection() * distance;

        if (orbiting) Rotate(eye, applicationFrame.cursorManager->GetCursorDelta() * ORBIT_SPEED);

        // Zooming scales the distance, so that it slows down when close to the target
        distance = glm::max(distance * glm::exp(-scroll * ZOOM_SPEED), MIN_DISTANCE);
        eye.SetPosition(target - eye.GetForwardDirection() * distance);
    }

}
