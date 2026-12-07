//
// Created by Nikolay Kanchevski on 28.10.25.
//

#pragma once

#include "../../Rendering/Viewport.h"
#include "../../Core/ApplicationFrame.h"
#include "../Controllers/FlyCameraController.h"
#include "../Controllers/OrbitCameraController.h"
#include "../Overlays/GizmoOverlay.h"

namespace SierraEngine
{

    struct ViewportPanelDrawInfo
    {
        std::string_view title = "Viewport";
        bool fullscreen = false;
    };

    struct ViewportPanelGizmoDrawInfo
    {
        GizmoOperation operation = GizmoOperation::Translate;
        Transform* transform = nullptr;
        const WorldTransform* worldTransform = nullptr;
    };

    class ViewportPanel final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit ViewportPanel(const ViewportCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        [[nodiscard]] bool Draw(const ApplicationFrame& applicationFrame, const CommandFrame& commandFrame, const ViewportPanelDrawInfo& drawInfo);
        void DrawGizmoOverlay(const ViewportPanelGizmoDrawInfo& drawInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] Viewport& GetViewport() noexcept { return viewport; }
        [[nodiscard]] const Viewport& GetViewport() const noexcept { return viewport; }

        [[nodiscard]] std::optional<Vector2> GetClickPosition() const noexcept { return clickPosition; }

        /* --- COPY SEMANTICS --- */
        ViewportPanel(const ViewportPanel&) = delete;
        ViewportPanel& operator=(const ViewportPanel&) = delete;

        /* --- MOVE SEMANTICS --- */
        ViewportPanel(ViewportPanel&&) noexcept = default;
        ViewportPanel& operator=(ViewportPanel&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~ViewportPanel() noexcept = default;

    private:
        Viewport viewport;
        GizmoOverlay gizmo = { };

        // Where image was drawn this frame, for gizmo overlay to be drawn over it afterwards
        ImGuiWindow* imageWindow = nullptr;
        Vector2 imagePosition = { };
        Sierra::Dimensions2D imageDimensions = { };

        FlyCameraController flyCameraController = { };
        OrbitCameraController orbitCameraController = { };
        bool cursorCaptured = false;

        bool clickBegun = false;                             // Whether left mouse button was pressed over image, so releasing it there clicks it
        std::optional<Vector2> clickPosition = std::nullopt; // Where image was clicked this frame, from [0, 0] at its top-left corner to [1, 1] at its bottom-right one

        void ReleaseCursor(const ApplicationFrame& applicationFrame);

    };

}
