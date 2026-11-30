//
// Created by Nikolay Kanchevski on 30.11.26.
//

#include "EditorCameraController.h"

namespace SierraEngine
{

    namespace
    {
        constexpr float32 MAX_PITCH = 89.0f;
    }

    /* --- POLLING METHODS --- */

    void EditorCameraController::Rotate(Transform& eye, const Vector2 rotation)
    {
        Vector3 eyeRotation = eye.GetRotation() + Vector3(rotation, 0.0f);

        // Rotations are kept within [0, 360), so pitch is brought back to [-180, 180) before being clamped short of straight up or down, past which the view would flip
        const float32 pitch = eyeRotation.y >= 180.0f ? eyeRotation.y - 360.0f : eyeRotation.y;
        eyeRotation.y = glm::clamp(pitch, -MAX_PITCH, MAX_PITCH);
        eye.SetRotation(eyeRotation);
    }

}
