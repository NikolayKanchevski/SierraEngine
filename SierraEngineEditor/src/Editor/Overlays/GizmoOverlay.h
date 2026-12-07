//
// Created by Nikolay Kanchevski on 12.6.26.
//

#pragma once

#include <Sierra/src/Utilities/Dimensions.h>
#include <SierraEngine/src/Scene/Components/Camera.h>
#include <SierraEngine/src/Scene/Components/WorldTransform.h>

namespace SierraEngine
{

    enum class GizmoOperation : uint8
    {
        Translate,
        Rotate,
        Scale,
        Universal
    };

    struct GizmoDrawInfo
    {
        Vector2 position = { };
        Sierra::Dimensions2D dimensions = { };
        GizmoOperation operation = GizmoOperation::Translate;

        Transform& eye;
        const Camera& camera;
        float32 viewDistance = 10.0f;

        Transform* transform;
        const WorldTransform* worldTransform;
    };

    class GizmoOverlay final
    {
    public:
        /* --- CONSTRUCTORS --- */
        GizmoOverlay() noexcept = default;

        /* --- POLLING METHODS --- */
        void Draw(const GizmoDrawInfo& drawInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool IsHovered() const noexcept { return hovered; }

        /* --- COPY SEMANTICS --- */
        GizmoOverlay(const GizmoOverlay&) = delete;
        GizmoOverlay& operator=(const GizmoOverlay&) = delete;

        /* --- MOVE SEMANTICS --- */
        GizmoOverlay(GizmoOverlay&&) noexcept = default;
        GizmoOverlay& operator=(GizmoOverlay&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~GizmoOverlay() noexcept = default;

    private:
        bool hovered = false;

    };

}
