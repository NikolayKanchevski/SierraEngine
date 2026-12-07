//
// Created by Nikolay Kanchevski on 17.11.26.
//

#pragma once
#include <SierraEngine/src/Scene/Scene.h>

#include "ModalManager.h"

namespace SierraEngine
{

    struct EditorFrame
    {
        ModalManager& modalManager;
        Scene* scene;
    };

}
