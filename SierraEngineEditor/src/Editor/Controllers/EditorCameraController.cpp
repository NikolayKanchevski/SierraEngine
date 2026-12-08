//
// Created by Nikolay Kanchevski on 30.11.26.
//

#include "EditorCameraController.h"

#include <SierraEngine/src/Scene/Components/Transform.h>

namespace SierraEngine
{

    namespace
    {
        constexpr f32 MAX_PITCH = 89.0f;
    }

    /* --- POLLING METHODS --- */

    void EditorCameraController::Rotate(Transform& eye, const f32x2 rotation)
    {
        // Clamp pitch short of straight up or down, past which the view would flip
        eye.rotation = WrapDegrees(eye.rotation + f32x3(rotation, 0.0f));
        eye.rotation.y = glm::clamp(eye.rotation.y, -MAX_PITCH, MAX_PITCH);
    }

}
