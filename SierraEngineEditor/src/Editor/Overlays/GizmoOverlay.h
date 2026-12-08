//
// Created by Nikolay Kanchevski on 12.6.26.
//

#pragma once

#include <Sierra/src/Utilities/Dimensions.h>
#include <SierraEngine/src/Scene/Components/Camera.h>
#include <SierraEngine/src/Scene/Components/WorldTransform.h>

namespace SierraEngine
{

    enum class GizmoOperation : u8
    {
        Translate,
        Rotate,
        Scale,
        Universal
    };

    struct GizmoDrawInfo
    {
        f32x2 position = { };
        Sierra::Dimensions2D dimensions = { };
        GizmoOperation operation = GizmoOperation::Translate;

        Transform& eye;
        const Camera& camera;
        f32 viewDistance = 10.0f;

        Transform* transform;
        const WorldTransform* worldTransform;
    };

    class GizmoOverlay final
    {
    public:
        /* --- CONSTRUCTORS --- */
        GizmoOverlay() = default;

        /* --- POLLING METHODS --- */
        void Draw(const GizmoDrawInfo& drawInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool IsHovered() const { return hovered; }

    private:
        bool hovered = false;

    };

}
