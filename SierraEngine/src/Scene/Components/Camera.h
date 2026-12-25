//
// Created by Nikolay Kanchevski on 25.10.24.
//

#pragma once

#include "../../Core/API.h"

#include "Transform.h"
#include "../Component.h"

namespace SierraEngine
{

    enum class ProjectionType : bool
    {
        Perspective,
        Orthographic
    };

    struct SIERRA_ENGINE_API Camera final : Component
    {
        ProjectionType projectionType = ProjectionType::Perspective;
        f32 nearClip = 0.01f;
        f32 farClip = 200.0f;
        f32 fieldOfView = 45.0f;

        /* --- GETTER METHODS --- */
        [[nodiscard]] f32x4x4 GetViewMatrix(const Transform& eye) const;
        [[nodiscard]] f32x4x4 GetProjectionMatrix(f32 width, f32 height) const;
    };

}
