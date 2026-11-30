//
// Created by Nikolay Kanchevski on 17.11.26.
//

#pragma once
#include "ModalManager.h"

namespace SierraEngine
{

    struct EditorFrame
    {
        ModalManager& modalManager;
        Scene* scene;
    };

}
