//
// Created by Nikolay Kanchevski on 28.10.25.
//

#pragma once

#include "../../Rendering/Viewport.h"
#include "../../Core/ApplicationFrame.h"
#include "../Controllers/FlyCameraController.h"
#include "../Controllers/OrbitCameraController.h"

namespace SierraEngine
{

    struct ViewportPanelDrawInfo
    {
        std::string_view title = "Viewport";
        bool fullscreen = false;
    };

    class ViewportPanel final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit ViewportPanel(const ViewportCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        [[nodiscard]] bool Draw(const ApplicationFrame& applicationFrame, const DrawFrame& drawFrame, const ViewportPanelDrawInfo& drawInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] Viewport& GetViewport() noexcept { return viewport; }
        [[nodiscard]] const Viewport& GetViewport() const noexcept { return viewport; }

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

        FlyCameraController flyCameraController = { };
        OrbitCameraController orbitCameraController = { };
        bool cursorCaptured = false;

        void ReleaseCursor(const ApplicationFrame& applicationFrame);

    };

}
