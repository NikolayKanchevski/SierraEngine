//
// Created by Nikolay Kanchevski on 16.11.26.
//

#pragma once

#include "../Core/Project.h"

namespace SierraEngine
{

    struct ApplicationFrame
    {
        Sierra::TimeStep timeStep = { };
        Project& project;

        const Sierra::PlatformContext& platformContext;
        Sierra::InputManager* inputManager = nullptr;
        Sierra::CursorManager* cursorManager = nullptr;
        Sierra::TouchManager* touchManager = nullptr;
    };

}