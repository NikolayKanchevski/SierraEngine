//
// Created by Nikolay Kanchevski on 16.11.26.
//

#pragma once

#include <Sierra/src/Platform/PlatformContext.h>

#include "../Core/Project.h"
#include "../Assets/EditorAssetManager.h"

namespace SierraEngine
{

    struct ApplicationFrame
    {
        Sierra::TimeStep timeStep = { };
        Project& project;
        EditorAssetManager& assetManager;

        const Sierra::PlatformContext& platformContext;
        Sierra::InputManager* inputManager = nullptr;
        Sierra::CursorManager* cursorManager = nullptr;
        Sierra::TouchManager* touchManager = nullptr;
    };

}