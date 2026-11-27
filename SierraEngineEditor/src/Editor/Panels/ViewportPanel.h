//
// Created by Nikolay Kanchevski on 24.10.24.
//

#pragma once

#include "../../Rendering/Viewport.h"

namespace SierraEngine
{

    struct ViewportPanelDrawInfo
    {
        std::string_view title = "Viewport";
        Viewport& viewport;
        const DrawFrame& drawFrame;
        Sierra::TimeStep timeStep = { };

        bool fullscreen = false;
    };

    namespace ViewportPanel
    {
        // Returns whether the viewport is to be fullscreen from the next frame on
        [[nodiscard]] bool Draw(const ViewportPanelDrawInfo& drawInfo);
    }

}